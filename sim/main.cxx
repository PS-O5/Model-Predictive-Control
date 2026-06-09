#include <iostream>
#include <fstream>
#include <cmath>
#include "fgm_solver.hxx"

int main() {
    // 1. Physical Parameters
    const double m_r = 0.05;   // kg*m
    const double I_1 = 0.02;   // kg*m^2
    const double I_w = 0.001;  // kg*m^2
    const double g   = 9.81;   // m/s^2

    // 2. Continuous-Time Matrices (Ac, Bc)
    Eigen::Matrix4d Ac = Eigen::Matrix4d::Zero();
    Ac(0, 1) = 1.0;
    Ac(1, 0) = (m_r * g) / I_1;
    Ac(2, 3) = 1.0;
    Ac(3, 0) = -(m_r * g) / I_1;

    Eigen::Vector4d Bc = Eigen::Vector4d::Zero();
    Bc(1) = -1.0 / I_1;
    Bc(3) = (1.0 / I_w) + (1.0 / I_1);

    // Verify open-loop instability
    Eigen::EigenSolver<Eigen::Matrix4d> open_loop_solver(Ac);
    std::cout << "Open-loop Eigenvalues:\n" << open_loop_solver.eigenvalues() << "\n\n";

    // 3. Controller Tuning & Constraints
    Eigen::Matrix4d Q = Eigen::Matrix4d::Zero();
    Q(0, 0) = 200.0; // Heavily penalize pendulum angle error
    Q(1, 1) = 20.0;   // Pendulum velocity
    Q(2, 2) = 0.0;  // Wheel angle drift
    Q(3, 3) = 0.1;   // Wheel velocity

    double R = 0.1;           // Cost of control effort
    double Ts = 0.01;         // 100 Hz
    double u_max = 0.5;       // Hard torque limit (Nm)
    int fgm_iterations = 100;  // Hot loop iteration count

    FGMSolver solver(Ac, Bc, Q, R, Ts, u_max);
    Eigen::Matrix4d Ad = solver.getAd();
    Eigen::Vector4d Bd = solver.getBd();

    // 4. Initial Condition: 45 Degrees
    Eigen::Vector4d x;
    x << (45.0 * M_PI / 180.0), 0.0, 0.0, 0.0;

    std::ofstream log("results.csv");
    log << "t,theta,theta_dot,phi,phi_dot,u\n";

    // Gate Check Tracking Variables
    bool constraint_saturated = false;
    int sim_steps = 400; // 4 seconds

    // 5. Simulation Loop
    for (int k = 0; k < sim_steps; ++k) {
        double t = k * Ts;
        
        // Execute solver
        double u = solver.solve(x, fgm_iterations);

        // Check if constraint is active
        if (std::abs(u) >= u_max - 1e-4) {
            constraint_saturated = true;
        }

        // Log states and control
        log << t << "," << x(0) << "," << x(1) << "," 
            << x(2) << "," << x(3) << "," << u << "\n";

        // Step physics forward using exact ZOH discrete matrices
        x = Ad * x + Bd * u;
    }
    
    log.close();

    // 6. Gate 1 Condition Check
    double final_angle_abs = std::abs(x(0));
    std::cout << "--- GATE 1 CHECK ---\n";
    std::cout << "Final Absolute Angle: " << final_angle_abs << " radians\n";
    std::cout << "Constraint Saturated: " << (constraint_saturated ? "true" : "false") << "\n";

    if (final_angle_abs >= 0.05) {
        std::cerr << "[FAIL] Pendulum failed to stabilize.\n";
        return 1;
    }
    if (!constraint_saturated) {
        std::cerr << "[FAIL] Torque constraint never saturated. This is just LQR.\n";
        return 1;
    }

    std::cout << "[PASS] Pendulum stabilized and constraints were active.\n";
    return 0;
}
