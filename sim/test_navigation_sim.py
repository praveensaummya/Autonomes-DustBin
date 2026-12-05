import math
import unittest

from navigation_sim import (
    ControllerConfig,
    SimConfig,
    heading_fusion_rmse,
    run_route,
    wrap_angle,
)


class NavigationSimulationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.route = [
            (1000.0, 0.0),
            (1000.0, 1000.0),
            (-500.0, 1000.0),
            (0.0, 0.0),
        ]
        self.sim = SimConfig(
            right_scale=0.97,
            gyro_bias_deg_s=0.5,
            gyro_noise_deg_s=0.2,
        )

    def test_tuned_controller_completes_multi_turn_route(self) -> None:
        route_set = [
            self.route,
            [(0.0, 1000.0), (1000.0, 1000.0), (1000.0, 0.0), (-1000.0, 0.0), (0.0, 0.0)],
        ]
        tuned_steps = []
        baseline_steps = []
        tuned_errors = []
        baseline_errors = []
        for seed in range(1, 6):
            for route in route_set:
                tuned_truth, _, steps, complete = run_route(
                    route, ControllerConfig(), alpha=0.9, sim=self.sim, seed=seed
                )
                self.assertTrue(complete)
                tuned_steps.append(steps)
                tuned_errors.append(math.hypot(
                    tuned_truth.x - route[-1][0], tuned_truth.y - route[-1][1]
                ))

                baseline_truth, _, steps, complete = run_route(
                    route,
                    ControllerConfig(),
                    alpha=0.85,
                    sim=self.sim,
                    legacy_controller=True,
                    seed=seed,
                )
                self.assertTrue(complete)
                baseline_steps.append(steps)
                baseline_errors.append(math.hypot(
                    baseline_truth.x - route[-1][0], baseline_truth.y - route[-1][1]
                ))

        self.assertLess(sum(tuned_steps), sum(baseline_steps))
        self.assertLess(sum(tuned_errors), sum(baseline_errors))

    def test_encoder_correction_reduces_heading_error_vs_gyro_only(self) -> None:
        fused_error = heading_fusion_rmse(0.9, self.sim)
        gyro_only_error = heading_fusion_rmse(1.0, self.sim)
        self.assertLess(fused_error, gyro_only_error)

    def test_angle_wrap_handles_pi_boundary(self) -> None:
        self.assertAlmostEqual(wrap_angle(math.pi + 0.1), -math.pi + 0.1)


if __name__ == "__main__":
    unittest.main()
