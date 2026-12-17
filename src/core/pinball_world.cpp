#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>

namespace core {

namespace {

float ballDensityForType(BallType type) {
    switch (type) {
        case BallType::Volt: return 1.8f;
        case BallType::Iron: return 2.6f;
        case BallType::Mini: return 1.2f;
        case BallType::Silver:
        default: return 2.0f;
    }
}

float ballRadiusForType(BallType type) {
    return (type == BallType::Mini) ? 5.0f : 7.0f;
}

} // namespace

PinballWorld::~PinballWorld() {
    shutdown();
}

bool PinballWorld::init(const data::TableDef& table, const cfg::TuningConfig& tuning) {
    shutdown();
    table_ = &table;
    tuning_ = tuning;

    world_ = std::make_unique<b2World>(b2Vec2(0.0f, tuning_.gravityMps2));
    world_->SetAllowSleeping(true);
    world_->SetContactListener(&contactListener_);

    buildTableGeometry();
    reset();
    return true;
}

void PinballWorld::shutdown() {
    clearBalls();
    flippers_[0] = {};
    flippers_[1] = {};
    groundBody_ = nullptr;
    world_.reset();
    table_ = nullptr;
    wallSegments_.clear();
    circleFixtures_.clear();
    polygonFixtures_.clear();
}

void PinballWorld::reset() {
    clearBalls();
    pendingHitCount_ = 0;
    plungerCharge01_ = 0.0f;
    prevPlungerHeld_ = false;
    spinnerAngleRad_ = 0.0f;
    spinnerVelRadPerSec_ = 0.0f;
    spinnerTickAccum_ = 0.0f;
    spinnerCooldown_ = 0.0f;
    ballSaveTimer_ = 0.0f;
    ballSaveArmed_ = false;
    nudgeHeat_ = 0.0f;
    nudgeCooldown_ = 0.0f;
    tilted_ = false;
    comboCount_ = 0;
    comboDecayTimer_ = 0.0f;
    lightShow_.setBaseMode(LightMode::Idle);
    lightShow_.update(0.0f, 0);

    for (int i = 0; i < data::kMaxBumpers; ++i) {
        bumperSnaps_[i].flashTimer = 0.0f;
        bumperSnaps_[i].recoil01 = 0.0f;
        bumperCooldowns_[i] = 0.0f;
    }
    for (int i = 0; i < data::kMaxSlingshots; ++i) {
        slingshotSnaps_[i].flashTimer = 0.0f;
        slingCooldowns_[i] = 0.0f;
    }
    if (world_) {
        const data::FlipperDef fDefs[2] = {table_->leftFlipper, table_->rightFlipper};
        for (int i = 0; i < 2; ++i) {
            if (flippers_[i].body) {
                flippers_[i].body->SetTransform(
                    b2Vec2(cfg::pxToM(fDefs[i].pivotPx.x), cfg::pxToM(fDefs[i].pivotPx.y)),
                    fDefs[i].restAngleRad);
                flippers_[i].body->SetAngularVelocity(0.0f);
                flippers_[i].prevPressed = false;
            }
        }
    }
    syncSnapshotsAndWireframes();
}

void PinballWorld::applyTuning(const cfg::TuningConfig& tuning) {
    tuning_ = tuning;
    if (!world_) return;

    world_->SetGravity(b2Vec2(0.0f, tuning_.gravityMps2));
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active || !balls_[i].body || !balls_[i].fixture) continue;
        balls_[i].body->SetLinearDamping(tuning_.ballLinearDamping);
        balls_[i].fixture->SetRestitution(tuning_.ballRestitution);
        balls_[i].fixture->SetFriction(tuning_.ballFriction);
        balls_[i].body->SetAwake(true);
    }
    for (int i = 0; i < 2; ++i) {
        if (flippers_[i].fixture) {
            flippers_[i].fixture->SetRestitution(tuning_.flipperRestitution);
        }
        if (flippers_[i].joint) {
            flippers_[i].joint->SetMaxMotorTorque(tuning_.flipperMaxTorqueNm);
        }
    }
}

int PinballWorld::spawnBall(float xPx, float yPx, BallType type, float vxMps, float vyMps) {
    if (!world_ || !table_) return -1;

    int slot = -1;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return -1;

    const float radiusPx = ballRadiusForType(type);
    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position.Set(cfg::pxToM(xPx), cfg::pxToM(yPx));
    bd.linearVelocity.Set(vxMps, vyMps);
    bd.linearDamping = tuning_.ballLinearDamping;
    bd.angularDamping = 0.05f;
    bd.bullet = true;
    bd.fixedRotation = false;
    b2Body* body = world_->CreateBody(&bd);
    if (!body) return -1;

    b2CircleShape circle;
    circle.m_radius = cfg::pxToM(radiusPx);

    b2FixtureDef fd;
    fd.shape = &circle;
    fd.density = ballDensityForType(type);
    fd.restitution = tuning_.ballRestitution;
    fd.friction = tuning_.ballFriction;
    fd.userData.pointer = packFixtureData(FixtureKind::Ball, slot);

    BallSlot& bs = balls_[slot];
    bs = {};
    bs.body = body;
    bs.fixture = body->CreateFixture(&fd);
    bs.active = true;
    bs.type = type;
    bs.radiusPx = radiusPx;
    bs.inShooterLane = (xPx >= table_->shooterLaneMinXPx);

    BallSnapshot& snap = ballSnaps_[slot];
    snap = {};
    snap.active = true;
    snap.type = type;
    snap.xPx = xPx;
    snap.yPx = yPx;
    snap.vxPx = cfg::mToPx(vxMps);
    snap.vyPx = cfg::mToPx(vyMps);
    snap.radiusPx = radiusPx;
    pushTrailSample(snap, xPx, yPx);

    if (bs.inShooterLane) {
        ballSaveArmed_ = true;
    } else if (ballSaveTimer_ <= 0.0f && tuning_.ballSaveSec > 0.0f) {
        ballSaveTimer_ = tuning_.ballSaveSec;
        ballSaveArmed_ = false;
    }
    return slot;
}

int PinballWorld::spawnBallInShooter(BallType type) {
    if (!table_) return -1;
    return spawnBall(table_->plungerSpawnPx.x, table_->plungerSpawnPx.y, type, 0.0f, 0.0f);
}

void PinballWorld::clearBalls() {
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        destroyBallSlot(i);
    }
}

void PinballWorld::destroyBallSlot(int idx) {
    if (balls_[idx].body && world_) {
        world_->DestroyBody(balls_[idx].body);
    }
    balls_[idx] = {};
    ballSnaps_[idx] = {};
}

int PinballWorld::activeBallCount() const {
    int count = 0;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (balls_[i].active) ++count;
    }
    return count;
}

void PinballWorld::step(float dtSec, const PinballInput& input, EventBus& bus, Rng& rng) {
    if (!world_ || !table_) return;

    for (int i = 0; i < table_->bumperCount; ++i) {
        bumperSnaps_[i].flashTimer = std::max(0.0f, bumperSnaps_[i].flashTimer - dtSec);
        bumperSnaps_[i].recoil01 = std::max(0.0f, bumperSnaps_[i].recoil01 - dtSec * 6.5f);
        bumperCooldowns_[i] = std::max(0.0f, bumperCooldowns_[i] - dtSec);
    }
    for (int i = 0; i < table_->slingshotCount; ++i) {
        slingshotSnaps_[i].flashTimer = std::max(0.0f, slingshotSnaps_[i].flashTimer - dtSec);
        slingCooldowns_[i] = std::max(0.0f, slingCooldowns_[i] - dtSec);
    }
    spinnerCooldown_ = std::max(0.0f, spinnerCooldown_ - dtSec);
    if (comboDecayTimer_ > 0.0f) {
        comboDecayTimer_ = std::max(0.0f, comboDecayTimer_ - dtSec);
        if (comboDecayTimer_ == 0.0f) comboCount_ = 0;
    }
    if (ballSaveTimer_ > 0.0f) {
        ballSaveTimer_ = std::max(0.0f, ballSaveTimer_ - dtSec);
    }

    updateFlippers(input, bus);
    updatePlunger(input, rng);
    updateNudge(dtSec, input, bus);

    const float subDt = dtSec / static_cast<float>(cfg::kPhysicsSubSteps);
    const float maxSpeedSq = tuning_.ballMaxSpeedMps * tuning_.ballMaxSpeedMps;
    for (int sub = 0; sub < cfg::kPhysicsSubSteps; ++sub) {
        world_->Step(subDt, cfg::kBox2DVelIters, cfg::kBox2DPosIters);
        processPendingHits(bus, rng);

        for (int i = 0; i < cfg::kMaxBalls; ++i) {
            if (!balls_[i].active || !balls_[i].body || balls_[i].captured) continue;
            b2Vec2 vel = balls_[i].body->GetLinearVelocity();
            const float spdSq = vel.LengthSquared();
            if (spdSq > maxSpeedSq && spdSq > 0.0001f) {
                vel *= (tuning_.ballMaxSpeedMps / std::sqrt(spdSq));
                balls_[i].body->SetLinearVelocity(vel);
            }
        }
    }

    if (spinnerVelRadPerSec_ > 0.25f) {
        const float dAng = spinnerVelRadPerSec_ * dtSec;
        spinnerAngleRad_ += dAng;
        spinnerTickAccum_ += dAng;
        while (spinnerTickAccum_ >= 3.14159265f) {
            spinnerTickAccum_ -= 3.14159265f;
            bus.push({EventType::SpinnerTick, table_->spinner.centerPx.x, table_->spinner.centerPx.y, 0.8f, 1, 0});
        }
        spinnerVelRadPerSec_ = std::max(0.0f, spinnerVelRadPerSec_ - 18.0f * dtSec);
    } else {
        spinnerVelRadPerSec_ = 0.0f;
    }

    updateHolesAndDrains(dtSec, bus, rng);

    const int activeBalls = activeBallCount();
    if (tilted_) {
        lightShow_.setBaseMode(LightMode::Tilt);
    } else if (activeBalls > 1) {
        lightShow_.setBaseMode(LightMode::Multiball);
    } else if (comboCount_ >= 2) {
        lightShow_.setBaseMode(LightMode::Combo);
    } else {
        lightShow_.setBaseMode(LightMode::Idle);
    }
    lightShow_.update(dtSec, comboCount_);
    for (int i = 0; i < table_->ledCount; ++i) {
        ledStates_[i] = lightShow_.sample(i, table_->ledCount);
    }

    syncSnapshotsAndWireframes();
}

void PinballWorld::pushTrailSample(BallSnapshot& snap, float xPx, float yPx) {
    snap.trail[snap.trailHead] = {xPx, yPx};
    snap.trailHead = (snap.trailHead + 1) % BallSnapshot::kTrailLen;
    if (snap.trailCount < BallSnapshot::kTrailLen) {
        ++snap.trailCount;
    }
}

void PinballWorld::syncSnapshotsAndWireframes() {
    circleFixtures_.resize(staticCircleCount_);
    polygonFixtures_.resize(staticPolyCount_);

    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        const BallSlot& bs = balls_[i];
        BallSnapshot& snap = ballSnaps_[i];
        snap.active = bs.active;
        snap.type = bs.type;
        snap.radiusPx = bs.radiusPx;
        snap.captured = bs.captured;
        if (!bs.active || !bs.body) continue;

        const b2Vec2 pos = bs.body->GetPosition();
        const b2Vec2 vel = bs.body->GetLinearVelocity();
        snap.xPx = cfg::mToPx(pos.x);
        snap.yPx = cfg::mToPx(pos.y);
        snap.vxPx = cfg::mToPx(vel.x);
        snap.vyPx = cfg::mToPx(vel.y);
        pushTrailSample(snap, snap.xPx, snap.yPx);

        circleFixtures_.push_back({snap.xPx, snap.yPx, snap.radiusPx, static_cast<uint8_t>(WireKind::Ball)});
    }

    for (int i = 0; i < 2; ++i) {
        const FlipperSlot& fl = flippers_[i];
        if (!fl.body || !fl.fixture) continue;

        const b2Transform xf = fl.body->GetTransform();
        flipperSnaps_[i].pivotXPx = cfg::mToPx(xf.p.x);
        flipperSnaps_[i].pivotYPx = cfg::mToPx(xf.p.y);
        flipperSnaps_[i].angleRad = fl.body->GetAngle();

        const b2PolygonShape* poly = static_cast<const b2PolygonShape*>(fl.fixture->GetShape());
        WirePoly wp{};
        wp.count = std::min<int>(poly->m_count, 8);
        wp.kind = static_cast<uint8_t>(WireKind::Flipper);
        for (int v = 0; v < wp.count; ++v) {
            const b2Vec2 worldV = b2Mul(xf, poly->m_vertices[v]);
            wp.verts[v] = {cfg::mToPx(worldV.x), cfg::mToPx(worldV.y)};
        }
        polygonFixtures_.push_back(wp);
    }
}

} // namespace core
