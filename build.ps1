$ErrorActionPreference = "Stop"

if (Test-Path ".\tools\build_assets.py") {
    Write-Host "[1/2] Generating pixel-art assets..." -ForegroundColor Cyan
    .\.venv\Scripts\python.exe .\tools\build_assets.py
}
if (Test-Path ".\tools\art_icons_v2.py") {
    .\.venv\Scripts\python.exe .\tools\art_icons_v2.py
}

# Preserve Phase 4.2/4.4 sprites (99..109) and Pass D unique icons (110..165) in gfx\content.t3s
$t3sPath = ".\gfx\content.t3s"
if (Test-Path $t3sPath) {
    $lines = [System.Collections.Generic.List[string]](Get-Content $t3sPath | Where-Object { $_.Trim() -ne "" })
    $extras = @(
        "../assets/raw/ball_ricochet.png",
        "../assets/raw/ball_merchant.png",
        "../assets/raw/ball_alchemist.png",
        "../assets/raw/ball_architect.png",
        "../assets/raw/ball_juggernaut.png",
        "../assets/raw/ball_phantom.png",
        "../assets/raw/ball_voidwalker.png",
        "../assets/raw/ball_overdrive.png",
        "../assets/raw/merchant_flip.png",
        "../assets/raw/merchant_flop.png",
        "../assets/raw/merchant_devil.png",
        "../assets/raw/ico_v2_volt_bolt.png",
        "../assets/raw/ico_v2_mini_split.png",
        "../assets/raw/ico_v2_mag_field.png",
        "../assets/raw/ico_v2_overclock.png",
        "../assets/raw/ico_v2_aegis_post.png",
        "../assets/raw/ico_v2_gold_burst.png",
        "../assets/raw/ico_v2_nova_blast.png",
        "../assets/raw/ico_v2_pin_turret.png",
        "../assets/raw/ico_v2_cursed_pact.png",
        "../assets/raw/ico_v2_lead_core.png",
        "../assets/raw/ico_v2_glass_flip.png",
        "../assets/raw/ico_v2_debt_tax.png",
        "../assets/raw/ico_v2_phoenix.png",
        "../assets/raw/ico_v2_last_stand.png",
        "../assets/raw/ico_v2_arc_relay.png",
        "../assets/raw/ico_v2_gold_mint.png",
        "../assets/raw/ico_v2_shatter_relic.png",
        "../assets/raw/ico_v2_auto_turret.png",
        "../assets/raw/ico_v2_copper_coil.png",
        "../assets/raw/ico_v2_live_wire.png",
        "../assets/raw/ico_v2_capacitor.png",
        "../assets/raw/ico_v2_volt_cell.png",
        "../assets/raw/ico_v2_surge_amp.png",
        "../assets/raw/ico_v2_ion_drone.png",
        "../assets/raw/ico_v2_supercond.png",
        "../assets/raw/ico_v2_brood_sac.png",
        "../assets/raw/ico_v2_drone_bay.png",
        "../assets/raw/ico_v2_micro_pod.png",
        "../assets/raw/ico_v2_split_lens.png",
        "../assets/raw/ico_v2_twin_relay.png",
        "../assets/raw/ico_v2_brood_crown.png",
        "../assets/raw/ico_v2_kin_battery.png",
        "../assets/raw/ico_v2_steel_toe.png",
        "../assets/raw/ico_v2_anvil_head.png",
        "../assets/raw/ico_v2_armor_crack.png",
        "../assets/raw/ico_v2_extra_ball.png",
        "../assets/raw/ico_v2_rebar_hull.png",
        "../assets/raw/ico_v2_rail_guide.png",
        "../assets/raw/ico_v2_coin_purse.png",
        "../assets/raw/ico_v2_vip_pass.png",
        "../assets/raw/ico_v2_gem_cutter.png",
        "../assets/raw/ico_v2_tax_bot.png",
        "../assets/raw/ico_v2_midas_hand.png",
        "../assets/raw/ico_v2_high_stake.png",
        "../assets/raw/ico_v2_dread_furnace.png",
        "../assets/raw/ico_v2_blood_chalice.png",
        "../assets/raw/ico_v2_curse_bone.png",
        "../assets/raw/ico_v2_hex_seal.png",
        "../assets/raw/ico_v2_wither_ring.png",
        "../assets/raw/ico_v2_glass_ball.png",
        "../assets/raw/ico_v2_chrono_cog.png",
        "../assets/raw/ico_v2_time_piece.png",
        "../assets/raw/ico_v2_guard_bot.png",
        "../assets/raw/ico_v2_aegis_crown.png",
        "../assets/raw/ico_v2_warp_anchor.png",
        "../assets/raw/ico_v2_eclipse_orb.png",
        "../assets/raw/ball_rainbow.png",
        "../assets/raw/ball_cluster.png",
        "../assets/raw/ico_v3_volt_bumpers.png",
        "../assets/raw/ico_v3_midas_bumpers.png",
        "../assets/raw/ico_v3_vampire_flippers.png",
        "../assets/raw/ico_v3_ignition_flippers.png",
        "../assets/raw/ico_v3_ricochet_rails.png",
        "../assets/raw/ico_v3_gravity_rails.png",
        "../assets/raw/ico_v3_plasma_kickback.png",
        "../assets/raw/ico_v3_overdrive_board.png"
    )
    $changed = $false
    foreach ($e in $extras) {
        if (-not $lines.Contains($e)) {
            $lines.Add($e)
            $changed = $true
        }
    }
    if ($changed) {
        $lines -join "`n" | Set-Content -Encoding ASCII $t3sPath
    }
}

Write-Host "[2/2] Compiling pinrogue.3dsx..." -ForegroundColor Cyan
$msysPath = [regex]::Replace(($PWD.Path -replace "\\", "/"), "^([A-Za-z]):", { param($m) "/" + $m.Groups[1].Value.ToLower() })
$bashCmd = 'source /etc/profile.d/devkit-env.sh && export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH" && cd "' + $msysPath + '" && make -j4'
& "C:\devkitPro\msys2\usr\bin\bash.exe" -lc $bashCmd

if ($LASTEXITCODE -eq 0) {
    Write-Host "Build succeeded!" -ForegroundColor Green
} else {
    Write-Host "Build failed with exit code $LASTEXITCODE" -ForegroundColor Red
    exit $LASTEXITCODE
}
