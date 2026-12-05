#!/usr/bin/env python3
"""Deterministic differential-drive simulator for navigation and heading fusion."""

from __future__ import annotations

import argparse
import math
import random
from dataclasses import dataclass
from typing import Iterable


def wrap_angle(angle: float) -> float:
    return (angle + math.pi) % (2 * math.pi) - math.pi


@dataclass(frozen=True)
class SimConfig:
    wheel_diameter_mm: float = 65.0
    wheel_base_mm: float = 150.0
    ticks_per_revolution: float = 20.0
    max_wheel_speed_mm_s: float = 220.0
    max_pwm: int = 255
    control_hz: float = 50.0
    gyro_bias_deg_s: float = 0.2
    gyro_noise_deg_s: float = 0.08
    left_scale: float = 1.0
    right_scale: float = 0.97

    @property
    def dt(self) -> float:
        return 1.0 / self.control_hz

    @property
    def tick_distance_mm(self) -> float:
        return math.pi * self.wheel_diameter_mm / self.ticks_per_revolution


@dataclass
class Pose:
    x: float = 0.0
    y: float = 0.0
    theta: float = 0.0


class DifferentialDrive:
    def __init__(self, config: SimConfig, seed: int = 1) -> None:
        self.config = config
        self.rng = random.Random(seed)
        self.truth = Pose()
        self.estimate = Pose()
        self.encoder_theta = 0.0
        self.gyro_integrated_theta = 0.0
        self.tick_remainder_left = 0.0
        self.tick_remainder_right = 0.0

    def step(self, left_pwm: float, right_pwm: float, alpha: float) -> None:
        cfg = self.config
        dt = cfg.dt
        left_mm = (
            left_pwm / cfg.max_pwm * cfg.max_wheel_speed_mm_s * cfg.left_scale * dt
        )
        right_mm = (
            right_pwm / cfg.max_pwm * cfg.max_wheel_speed_mm_s * cfg.right_scale * dt
        )

        dtheta_truth = (right_mm - left_mm) / cfg.wheel_base_mm
        distance_truth = (left_mm + right_mm) / 2.0
        midpoint_theta = self.truth.theta + dtheta_truth / 2.0
        self.truth.x += distance_truth * math.cos(midpoint_theta)
        self.truth.y += distance_truth * math.sin(midpoint_theta)
        self.truth.theta = wrap_angle(self.truth.theta + dtheta_truth)

        self.tick_remainder_left += left_mm
        self.tick_remainder_right += right_mm
        left_ticks = math.trunc(self.tick_remainder_left / cfg.tick_distance_mm)
        right_ticks = math.trunc(self.tick_remainder_right / cfg.tick_distance_mm)
        self.tick_remainder_left -= left_ticks * cfg.tick_distance_mm
        self.tick_remainder_right -= right_ticks * cfg.tick_distance_mm
        enc_left = left_ticks * cfg.tick_distance_mm
        enc_right = right_ticks * cfg.tick_distance_mm
        encoder_distance = (enc_left + enc_right) / 2.0
        self.encoder_theta = wrap_angle(
            self.encoder_theta + (enc_right - enc_left) / cfg.wheel_base_mm
        )

        gyro_rate = (
            math.degrees(dtheta_truth)
            / dt
            + cfg.gyro_bias_deg_s
            + self.rng.gauss(0.0, cfg.gyro_noise_deg_s)
        )
        gyro_theta = self.gyro_integrated_theta + math.radians(gyro_rate) * dt
        if alpha >= 1.0:
            self.gyro_integrated_theta = gyro_theta
            fused_theta = gyro_theta
        else:
            correction = wrap_angle(self.encoder_theta - gyro_theta)
            fused_theta = wrap_angle(gyro_theta + (1.0 - alpha) * correction)
            self.gyro_integrated_theta = fused_theta

        midpoint_estimate_theta = self.estimate.theta + wrap_angle(
            fused_theta - self.estimate.theta
        ) / 2.0
        self.estimate.x += encoder_distance * math.cos(midpoint_estimate_theta)
        self.estimate.y += encoder_distance * math.sin(midpoint_estimate_theta)
        self.estimate.theta = fused_theta


@dataclass(frozen=True)
class ControllerConfig:
    cruise_pwm: float = 180.0
    max_command_pwm: float = 180.0
    min_pwm: float = 70.0
    turn_kp_pwm_per_rad: float = 150.0
    turn_in_place_angle_rad: float = 0.5
    slow_radius_mm: float = 100.0
    goal_radius_mm: float = 50.0


def controller_command(
    pose: Pose,
    target: tuple[float, float],
    config: ControllerConfig,
    legacy: bool = False,
) -> tuple[float, float, bool]:
    dx = target[0] - pose.x
    dy = target[1] - pose.y
    distance = math.hypot(dx, dy)
    if distance <= config.goal_radius_mm:
        return 0.0, 0.0, True

    heading_error = wrap_angle(math.atan2(dy, dx) - pose.theta)
    if legacy:
        if abs(heading_error) > 0.3:
            turn = 180.0 if heading_error > 0 else -180.0
            return -turn, turn, False
        return 180.0, 180.0, False

    correction = max(
        -180.0,
        min(180.0, config.turn_kp_pwm_per_rad * heading_error),
    )
    if abs(heading_error) > config.turn_in_place_angle_rad:
        base = 0.0
    else:
        scale = min(1.0, distance / config.slow_radius_mm)
        base = config.min_pwm + (config.cruise_pwm - config.min_pwm) * scale

    limit = config.max_command_pwm
    left = max(-limit, min(limit, base - correction))
    right = max(-limit, min(limit, base + correction))
    return left, right, False


def run_route(
    route: Iterable[tuple[float, float]],
    controller: ControllerConfig,
    alpha: float,
    sim: SimConfig = SimConfig(),
    max_seconds: float = 120.0,
    legacy_controller: bool = False,
    seed: int = 1,
) -> tuple[Pose, Pose, int, bool]:
    drive = DifferentialDrive(sim, seed=seed)
    steps = 0
    targets = list(route)
    target_index = 0
    while steps < int(max_seconds / sim.dt) and target_index < len(targets):
        left, right, reached = controller_command(
            drive.estimate,
            targets[target_index],
            controller,
            legacy=legacy_controller,
        )
        if reached:
            target_index += 1
            continue
        drive.step(left, right, alpha)
        steps += 1
    complete = target_index == len(targets)
    return drive.truth, drive.estimate, steps, complete


def heading_fusion_rmse(
    alpha: float, config: SimConfig = SimConfig(), seconds: float = 30.0
) -> float:
    drive = DifferentialDrive(config)
    steps = int(seconds / config.dt)
    squared_error = 0.0
    for step in range(steps):
        phase = step * config.dt
        left = 95.0 * math.sin(phase * 0.7)
        right = 95.0 * math.cos(phase * 0.7)
        drive.step(left, right, alpha)
        error = wrap_angle(drive.truth.theta - drive.estimate.theta)
        squared_error += error * error
    return math.sqrt(squared_error / steps)


def run_tuning_report() -> None:
    routes = [
        [(1000.0, 0.0), (1000.0, 1000.0), (-500.0, 1000.0), (0.0, 0.0)],
        [(0.0, 1000.0), (1000.0, 1000.0), (1000.0, 0.0), (-1000.0, 0.0), (0.0, 0.0)],
    ]
    config = SimConfig(right_scale=0.97, gyro_bias_deg_s=0.5, gyro_noise_deg_s=0.2)
    for label, alpha, kp, legacy in (
        ("existing", 0.85, 0.0, True),
        ("tuned", 0.90, 150.0, False),
    ):
        controller = ControllerConfig(turn_kp_pwm_per_rad=kp)
        steps_run = []
        endpoint_errors = []
        completed = 0
        for seed in range(1, 6):
            for route in routes:
                truth, _, steps, complete = run_route(
                    route,
                    controller,
                    alpha,
                    sim=config,
                    legacy_controller=legacy,
                    seed=seed,
                )
                completed += complete
                steps_run.append(steps)
                endpoint_errors.append(
                    math.hypot(truth.x - route[-1][0], truth.y - route[-1][1])
                )
        print(
            f"{label:8} completed={completed}/{len(steps_run)} "
            f"avg_steps={sum(steps_run)/len(steps_run):.1f} "
            f"avg_endpoint_error_mm={sum(endpoint_errors)/len(endpoint_errors):.1f} "
            f"max_endpoint_error_mm={max(endpoint_errors):.1f} "
            f"heading_rmse_rad={heading_fusion_rmse(alpha, config):.4f}"
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", action="store_true", help="print tuning comparison")
    args = parser.parse_args()
    if args.report:
        run_tuning_report()
