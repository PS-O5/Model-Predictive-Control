#pragma once

#include <Eigen/Dense>
#include <unsupported/Eigen/MatrixFunctions>
#include <algorithm>
#include <cmath>

class FGMSolver {
public:
    static constexpr int NX = 4;
    static constexpr int NU = 1;
    static constexpr int N = 40; // Prediction Horizon length

    FGMSolver(const Eigen::Matrix4d& Ac, const Eigen::Vector4d& Bc, 
              const Eigen::Matrix4d& Q, double R, 
              double Ts, double u_max) 
        : Ts_(Ts), u_max_(u_max) 
    {
        // 1. Exact ZOH Discretization using the Matrix Exponential
        Eigen::Matrix<double, NX + NU, NX + NU> M = Eigen::Matrix<double, NX + NU, NX + NU>::Zero();
        M.topLeftCorner<NX, NX>() = Ac * Ts_;
        M.topRightCorner<NX, NU>() = Bc * Ts_;
        
        Eigen::Matrix<double, NX + NU, NX + NU> Md = M.exp();
        Ad_ = Md.topLeftCorner<NX, NX>();
        Bd_ = Md.topRightCorner<NX, NU>();

        // 2. Build Condensed MPC Matrices (H and F) using heap allocation for setup
        Eigen::MatrixXd A_bar(NX * N, NX);
        Eigen::MatrixXd B_bar = Eigen::MatrixXd::Zero(NX * N, NU * N);
        Eigen::MatrixXd Q_bar = Eigen::MatrixXd::Zero(NX * N, NX * N);
        Eigen::MatrixXd R_bar = Eigen::MatrixXd::Zero(NU * N, NU * N);

        Eigen::Matrix4d A_pow = Ad_;
        for(int i = 0; i < N; ++i) {
            A_bar.block<NX, NX>(i * NX, 0) = A_pow;
            Q_bar.block<NX, NX>(i * NX, i * NX) = Q;
            R_bar.block<NU, NU>(i * NU, i * NU) = Eigen::Matrix<double, NU, NU>::Constant(R);
            
            for(int j = 0; j <= i; ++j) {
                Eigen::Matrix4d A_diff = Eigen::Matrix4d::Identity();
                for(int k = 0; k < (i - j); ++k) {
                    A_diff *= Ad_;
                }
                B_bar.block<NX, NU>(i * NX, j * NU) = A_diff * Bd_;
            }
            A_pow *= Ad_;
        }

        // Eigen will automatically assign the dynamically sized result back into 
        // our statically sized class members H_ and F_
        H_ = B_bar.transpose() * Q_bar * B_bar + R_bar;
        F_ = B_bar.transpose() * Q_bar * A_bar;

        // 3. Compute step size as 1 / max_eigenvalue(H)
        Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> es(H_);
        double L = es.eigenvalues().maxCoeff();
        step_size_ = 1.0 / L;

        U_prev_ = Eigen::Matrix<double, N, 1>::Zero();
    }

    double solve(const Eigen::Vector4d& x0, int max_iters) {
        Eigen::Matrix<double, N, 1> U;
        
        // Warm Start: Shift previous solution forward by one timestep
        for(int i = 0; i < N - 1; ++i) {
            U(i) = U_prev_(i + 1);
        }
        U(N - 1) = 0.0; 

        Eigen::Matrix<double, N, 1> Y = U;
        Eigen::Matrix<double, N, 1> grad;
        Eigen::Matrix<double, N, 1> U_new;

        // FGM Loop with Nesterov Momentum
        for(int i = 0; i < max_iters; ++i) {
            grad = H_ * Y + F_ * x0;
            U_new = Y - step_size_ * grad;
            
            // Hard torque constraint (Clip)
            U_new = U_new.cwiseMax(-u_max_).cwiseMin(u_max_);
            
            // Nesterov momentum calculation
            double momentum = static_cast<double>(i) / (i + 3.0);
            Y = U_new + momentum * (U_new - U);
            U = U_new;
        }

        U_prev_ = U;
        return U(0); // Return only the first control action
    }

    // Expose discrete matrices for the simulation loop
    Eigen::Matrix4d getAd() const { return Ad_; }
    Eigen::Vector4d getBd() const { return Bd_; }

private:
    double Ts_;
    double u_max_;
    double step_size_;
    
    Eigen::Matrix4d Ad_;
    Eigen::Vector4d Bd_;
    
    Eigen::Matrix<double, N, N> H_;
    Eigen::Matrix<double, N, NX> F_;
    Eigen::Matrix<double, N, 1> U_prev_;
};
