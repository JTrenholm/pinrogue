#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace core {

namespace {

b2Vec2 toMeters(const data::Vec2& p) {
    return b2Vec2(cfg::pxToM(p.x), cfg::pxToM(p.y));
}

void appendOrientedBoxWire(std::vector<WirePoly>& out, float cx, float cy,
                           float hw, float hh, float angleRad, WireKind kind) {
    const float c = std::cos(angleRad);
    const float s = std::sin(angleRad);
    const data::Vec2 local[4] = { {-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh} };
    WirePoly wp{};
    wp.count = 4;
    wp.kind = static_cast<uint8_t>(kind);
    for (int i = 0; i < 4; ++i) {
        wp.verts[i] = {
            cx + local[i].x * c - local[i].y * s,
            cy + local[i].x * s + local[i].y * c
        };
    }
    out.push_back(wp);
}

} // namespace

void PinballWorld::buildTableGeometry() {
    wallSegments_.clear();
    circleFixtures_.clear();
    polygonFixtures_.clear();
    circleFixtures_.reserve(40);
    polygonFixtures_.reserve(40);
    for (int i = 0; i < data::kMaxBumpers; ++i) bumperFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxGears; ++i) gearFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxMovingObstacles; ++i) {
        movingObstacleBodies_[i] = nullptr;
        movingObstacleFixtures_[i] = nullptr;
    }
    for (int i = 0; i < kMaxRetractWallFixtures; ++i) retractWallFixtures_[i] = nullptr;
    retractWallFixtureCount_ = 0;
    for (int i = 0; i < data::kMaxDropTargets; ++i) dropTargetFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxHoles; ++i) alcoveGateFixtures_[i] = nullptr;
    centerPostFixture_ = nullptr;
    kickbackFixture_ = nullptr;

    b2BodyDef groundDef;
    groundDef.type = b2_staticBody;
    groundBody_ = world_->CreateBody(&groundDef);

    std::vector<b2Vec2> outerPts;
    outerPts.reserve(40);
    const data::TableDef& t = *table_;
    auto pushPx = [&](float x, float y) { outerPts.push_back(toMeters({x, y})); };

    pushPx(t.drainRightXPx, static_cast<float>(t.boardH - 2));
    pushPx(t.rightPlayfieldXPx, t.funnelTopYPx);
    pushPx(t.rightPlayfieldXPx, t.wallShoulderYPx);
    pushPx(t.dividerCenterXPx, t.dividerTopYPx);
    pushPx(t.shooterLaneMinXPx, t.wallShoulderYPx);
    pushPx(t.shooterLaneMinXPx, t.shooterFloorYPx);
    pushPx(t.shooterLaneMaxXPx, t.shooterFloorYPx);
    pushPx(t.shooterLaneMaxXPx, t.wallShoulderYPx);

    const int segs = t.dome.segments;
    for (int i = segs - 1; i >= 0; --i) {
        const float u = static_cast<float>(i) / static_cast<float>(segs);
        outerPts.push_back(toMeters(data::evalCubicBezier(t.dome, u)));
    }

    pushPx(t.leftWallXPx, t.funnelTopYPx);
    pushPx(t.drainLeftXPx, static_cast<float>(t.boardH - 2));

    b2ChainShape outerChain;
    const b2Vec2 prevGhost = toMeters({t.drainRightXPx, static_cast<float>(t.boardH + 6)});
    const b2Vec2 nextGhost = toMeters({t.drainLeftXPx, static_cast<float>(t.boardH + 6)});
    outerChain.CreateChain(outerPts.data(), static_cast<int32>(outerPts.size()), prevGhost, nextGhost);

    b2FixtureDef wallFix;
    wallFix.shape = &outerChain;
    wallFix.friction = 0.06f;
    wallFix.restitution = 0.26f;
    wallFix.userData.pointer = packFixtureData(FixtureKind::Wall, 0);
    groundBody_->CreateFixture(&wallFix);

    for (size_t i = 0; i + 1 < outerPts.size(); ++i) {
        wallSegments_.push_back({
            cfg::mToPx(outerPts[i].x), cfg::mToPx(outerPts[i].y),
            cfg::mToPx(outerPts[i + 1].x), cfg::mToPx(outerPts[i + 1].y),
            static_cast<uint8_t>(WireKind::Wall)
        });
    }

    for (int w = 0; w < t.wallCount; ++w) {
        const auto& poly = t.walls[w];
        for (int p = 0; p + 1 < poly.count; ++p) {
            b2EdgeShape edge;
            edge.SetTwoSided(toMeters(poly.pts[p]), toMeters(poly.pts[p + 1]));
            b2FixtureDef ef;
            ef.shape = &edge;
            ef.friction = 0.05f;
            ef.restitution = 0.28f;
            ef.userData.pointer = packFixtureData(FixtureKind::Wall, w + 1);
            b2Fixture* fix = groundBody_->CreateFixture(&ef);
            if (poly.retractInBoss && retractWallFixtureCount_ < kMaxRetractWallFixtures) {
                retractWallFixtures_[retractWallFixtureCount_++] = fix;
            }

            wallSegments_.push_back({
                poly.pts[p].x, poly.pts[p].y,
                poly.pts[p + 1].x, poly.pts[p + 1].y,
                static_cast<uint8_t>(poly.retractInBoss ? WireKind::RetractWall : WireKind::Wall)
            });
        }
    }

    // Hard one-way shooter lane exit gate
    {
        b2EdgeShape gateEdge;
        gateEdge.SetTwoSided(toMeters(t.oneWayGate.a), toMeters(t.oneWayGate.b));
        b2FixtureDef gf;
        gf.shape = &gateEdge;
        gf.restitution = 0.35f;
        gf.userData.pointer = packFixtureData(FixtureKind::OneWayGate, 0);
        groundBody_->CreateFixture(&gf);

        wallSegments_.push_back({
            t.oneWayGate.a.x, t.oneWayGate.a.y,
            t.oneWayGate.b.x, t.oneWayGate.b.y,
            static_cast<uint8_t>(WireKind::OneWayGate)
        });
    }

    // Rounded rubber bumper posts & bumpers
    for (int i = 0; i < t.postCount; ++i) {
        const auto& p = t.posts[i];
        b2CircleShape circ; circ.m_p = toMeters(p.posPx); circ.m_radius = cfg::pxToM(p.radiusPx);
        b2FixtureDef pf; pf.shape = &circ; pf.restitution = 0.65f; pf.friction = 0.04f;
        pf.userData.pointer = packFixtureData(FixtureKind::Post, i);
        groundBody_->CreateFixture(&pf);
        circleFixtures_.push_back({p.posPx.x, p.posPx.y, p.radiusPx, static_cast<uint8_t>(WireKind::Post)});
    }
    for (int i = 0; i < t.bumperCount; ++i) {
        const auto& b = t.bumpers[i];
        b2CircleShape circ; circ.m_p = toMeters(b.posPx); circ.m_radius = cfg::pxToM(b.radiusPx);
        b2FixtureDef bf; bf.shape = &circ; bf.restitution = 0.85f; bf.friction = 0.02f;
        bf.userData.pointer = packFixtureData(FixtureKind::Bumper, i);
        bumperFixtures_[i] = groundBody_->CreateFixture(&bf);
        bumperSnaps_[i] = {b.posPx.x, b.posPx.y, b.radiusPx, b.isAmber, 0.0f, 0.0f};
        circleFixtures_.push_back({b.posPx.x, b.posPx.y, b.radiusPx, static_cast<uint8_t>(WireKind::Bumper)});
    }

    // Slingshots
    for (int i = 0; i < t.slingshotCount; ++i) {
        const auto& s = t.slingshots[i];
        b2Vec2 tri[3] = { toMeters(s.vertsPx[0]), toMeters(s.vertsPx[1]), toMeters(s.vertsPx[2]) };
        b2PolygonShape poly;
        poly.Set(tri, 3);
        b2FixtureDef sf;
        sf.shape = &poly;
        sf.restitution = 0.55f;
        sf.friction = 0.05f;
        sf.userData.pointer = packFixtureData(FixtureKind::Slingshot, i);
        groundBody_->CreateFixture(&sf);
        slingshotSnaps_[i] = {{s.vertsPx[0], s.vertsPx[1], s.vertsPx[2]}, s.isRight, 0.0f};
        WirePoly wp{};
        wp.count = 3;
        wp.kind = static_cast<uint8_t>(WireKind::Slingshot);
        for (int k = 0; k < 3; ++k) wp.verts[k] = s.vertsPx[k];
        polygonFixtures_.push_back(wp);
    }

    // Spinner sensor
    {
        b2PolygonShape spinBox;
        spinBox.SetAsBox(cfg::pxToM(t.spinner.halfW), cfg::pxToM(t.spinner.halfH),
                         toMeters(t.spinner.centerPx), 0.0f);
        b2FixtureDef sf;
        sf.shape = &spinBox;
        sf.isSensor = true;
        sf.userData.pointer = packFixtureData(FixtureKind::Spinner, 0);
        groundBody_->CreateFixture(&sf);
        appendOrientedBoxWire(polygonFixtures_, t.spinner.centerPx.x, t.spinner.centerPx.y,
                              t.spinner.halfW, t.spinner.halfH, 0.0f, WireKind::Spinner);
    }

    // Overhead wireform ramp entrance sensors & rotating gear hazards
    for (int r = 0; r < t.rampCount && r < data::kMaxRamps; ++r) {
        const auto& ramp = t.ramps[r];
        if (!ramp.enabled || ramp.ptCount < 2) continue;
        b2PolygonShape rampBox;
        rampBox.SetAsBox(cfg::pxToM(ramp.entryHalfW), cfg::pxToM(ramp.entryHalfH), toMeters(ramp.entryCenterPx), 0.0f);
        b2FixtureDef rf; rf.shape = &rampBox; rf.isSensor = true;
        rf.userData.pointer = packFixtureData(FixtureKind::RampEntry, r);
        groundBody_->CreateFixture(&rf);
        appendOrientedBoxWire(polygonFixtures_, ramp.entryCenterPx.x, ramp.entryCenterPx.y,
                              ramp.entryHalfW, ramp.entryHalfH, 0.0f, WireKind::RampEntry);
    }
    for (int g = 0; g < t.gearCount && g < data::kMaxGears; ++g) {
        const auto& gr = t.gears[g];
        b2CircleShape circ; circ.m_p = toMeters(gr.centerPx); circ.m_radius = cfg::pxToM(gr.radiusPx);
        b2FixtureDef gf; gf.shape = &circ; gf.restitution = 0.72f; gf.friction = 0.05f;
        gf.userData.pointer = packFixtureData(FixtureKind::GearHazard, g);
        gearFixtures_[g] = groundBody_->CreateFixture(&gf);
        gearSnaps_[g] = {gr.centerPx.x, gr.centerPx.y, gr.radiusPx, 0.0f, 0.0f};
        circleFixtures_.push_back({gr.centerPx.x, gr.centerPx.y, gr.radiusPx, static_cast<uint8_t>(WireKind::GearHazard)});
    }
    for (int m = 0; m < t.movingObstacleCount && m < data::kMaxMovingObstacles; ++m) {
        const auto& mo = t.movingObstacles[m];
        const float u = 0.5f - 0.5f * std::cos(mo.phaseOffset);
        const float px = mo.startPx.x + (mo.endPx.x - mo.startPx.x) * u;
        const float py = mo.startPx.y + (mo.endPx.y - mo.startPx.y) * u;
        b2BodyDef bd;
        bd.type = b2_kinematicBody;
        bd.position = toMeters({px, py});
        bd.bullet = true;
        b2Body* body = world_->CreateBody(&bd);
        b2CircleShape circ;
        circ.m_radius = cfg::pxToM(mo.radiusPx);
        b2FixtureDef mf;
        mf.shape = &circ;
        mf.restitution = 0.85f;
        mf.friction = 0.02f;
        mf.userData.pointer = packFixtureData(FixtureKind::MovingObstacle, m);
        movingObstacleFixtures_[m] = body->CreateFixture(&mf);
        movingObstacleBodies_[m] = body;
        movingObstacleSnaps_[m] = {px, py, mo.radiusPx, mo.isAmber, 0.0f, 0.0f};
    }
    if (t.hasWarpPair) {
        circleFixtures_.push_back({t.warpA.x, t.warpA.y, t.warpRadiusPx, static_cast<uint8_t>(WireKind::WarpPortal)});
        circleFixtures_.push_back({t.warpB.x, t.warpB.y, t.warpRadiusPx, static_cast<uint8_t>(WireKind::WarpPortal)});
    }

    for (int i = 0; i < t.rolloverCount; ++i) {
        const auto& r = t.rollovers[i];
        b2PolygonShape box; box.SetAsBox(cfg::pxToM(r.halfW), cfg::pxToM(r.halfH), toMeters(r.centerPx), 0.0f);
        b2FixtureDef rf; rf.shape = &box; rf.isSensor = true;
        rf.userData.pointer = packFixtureData(FixtureKind::Rollover, i);
        groundBody_->CreateFixture(&rf);
        appendOrientedBoxWire(polygonFixtures_, r.centerPx.x, r.centerPx.y, r.halfW, r.halfH, 0.0f, WireKind::Rollover);
    }
    for (int i = 0; i < t.dropTargetCount; ++i) {
        const auto& dt = t.dropTargets[i];
        b2PolygonShape box; box.SetAsBox(cfg::pxToM(dt.halfW), cfg::pxToM(dt.halfH), toMeters(dt.centerPx), dt.angleRad);
        b2FixtureDef df; df.shape = &box; df.restitution = 0.55f; df.friction = 0.05f;
        df.userData.pointer = packFixtureData(FixtureKind::DropTarget, i);
        dropTargetFixtures_[i] = groundBody_->CreateFixture(&df);
        appendOrientedBoxWire(polygonFixtures_, dt.centerPx.x, dt.centerPx.y, dt.halfW, dt.halfH, dt.angleRad, WireKind::DropTarget);
    }

    // Walled upper alcoves (hole sensor + solid lock gate collider)
    for (int i = 0; i < t.holeCount; ++i) {
        const auto& h = t.holes[i];
        b2CircleShape holeCirc;
        holeCirc.m_p = toMeters(h.posPx);
        holeCirc.m_radius = cfg::pxToM(h.radiusPx);
        b2FixtureDef hf;
        hf.shape = &holeCirc;
        hf.isSensor = true;
        hf.userData.pointer = packFixtureData(FixtureKind::Hole, i);
        groundBody_->CreateFixture(&hf);
        circleFixtures_.push_back({h.posPx.x, h.posPx.y, h.radiusPx, static_cast<uint8_t>(WireKind::Hole)});

        if (std::hypot(h.gateB.x - h.gateA.x, h.gateB.y - h.gateA.y) > 1.0f) {
            b2EdgeShape gateEdge;
            gateEdge.SetTwoSided(toMeters(h.gateA), toMeters(h.gateB));
            b2FixtureDef gf;
            gf.shape = &gateEdge;
            gf.restitution = 0.50f;
            gf.friction = 0.04f;
            gf.userData.pointer = packFixtureData(FixtureKind::AlcoveGate, i);
            alcoveGateFixtures_[i] = groundBody_->CreateFixture(&gf);
            wallSegments_.push_back({h.gateA.x, h.gateA.y, h.gateB.x, h.gateB.y,
                                     static_cast<uint8_t>(WireKind::AlcoveGate)});
        }
    }

    // Pop-up center save post (starts lowered)
    {
        b2CircleShape postCirc;
        postCirc.m_p = toMeters(t.centerPostPosPx);
        postCirc.m_radius = cfg::pxToM(t.centerPostRadiusPx);
        b2FixtureDef pf;
        pf.shape = &postCirc;
        pf.restitution = 0.85f;
        pf.friction = 0.04f;
        pf.filter.maskBits = 0x0000;
        pf.userData.pointer = packFixtureData(FixtureKind::CenterPost, 0);
        centerPostFixture_ = groundBody_->CreateFixture(&pf);
    }

    // Left outlane dynamic energy kickback sensor
    {
        const float kbHalfW = std::max(4.0f, t.kickbackHalfW - 1.5f);
        b2PolygonShape kbBox;
        kbBox.SetAsBox(cfg::pxToM(kbHalfW), cfg::pxToM(t.kickbackHalfH),
                       toMeters(t.kickbackCenterPx), 0.0f);
        b2FixtureDef kf;
        kf.shape = &kbBox;
        kf.isSensor = true;
        kf.userData.pointer = packFixtureData(FixtureKind::Kickback, 0);
        kickbackFixture_ = groundBody_->CreateFixture(&kf);
    }

    // End-pivoted dynamic flippers (2 main + up to 2 upper mid-deck flippers)
    flipperCount_ = 2 + std::max(0, std::min(2, t.upperFlipperCount));
    for (int i = 0; i < flipperCount_; ++i) {
        const data::FlipperDef fd = flipperDefAt(i);
        const float dir = fd.isRight ? -1.0f : 1.0f;
        const float len = cfg::pxToM(fd.lengthPx);
        const float rBase = cfg::pxToM((i < 2) ? 5.5f : 4.6f);
        const float rTip = cfg::pxToM((i < 2) ? 3.2f : 2.8f);

        b2BodyDef bd;
        bd.type = b2_dynamicBody;
        bd.position = toMeters(fd.pivotPx);
        bd.angle = fd.restAngleRad;
        bd.bullet = true;
        bd.allowSleep = false;
        flippers_[i].body = world_->CreateBody(&bd);

        b2Vec2 verts[6] = {
            {0.0f, -rBase}, {dir * len, -rTip}, {dir * (len + rTip * 0.6f), 0.0f},
            {dir * len, rTip}, {0.0f, rBase}, {-dir * rBase * 0.7f, 0.0f}
        };
        b2PolygonShape fShape;
        fShape.Set(verts, 6);

        b2FixtureDef ff;
        ff.shape = &fShape;
        ff.density = 1.4f;
        ff.restitution = tuning_.flipperRestitution;
        ff.friction = 0.14f;
        ff.userData.pointer = packFixtureData(FixtureKind::Flipper, i);
        flippers_[i].fixture = flippers_[i].body->CreateFixture(&ff);

        b2RevoluteJointDef jd;
        jd.bodyA = groundBody_;
        jd.bodyB = flippers_[i].body;
        jd.localAnchorA = toMeters(fd.pivotPx);
        jd.localAnchorB.Set(0.0f, 0.0f);
        jd.enableLimit = true;
        jd.lowerAngle = std::min(fd.restAngleRad, fd.activeAngleRad);
        jd.upperAngle = std::max(fd.restAngleRad, fd.activeAngleRad);
        jd.enableMotor = true;
        jd.maxMotorTorque = tuning_.flipperMaxTorqueNm * kFlipperTorqueScale;
        flippers_[i].joint = static_cast<b2RevoluteJoint*>(world_->CreateJoint(&jd));

        flipperSnaps_[i] = {fd.pivotPx.x, fd.pivotPx.y, fd.restAngleRad, fd.lengthPx, fd.isRight, false};
    }

    staticCircleCount_ = circleFixtures_.size();
    staticPolyCount_ = polygonFixtures_.size();
}
} // namespace core


