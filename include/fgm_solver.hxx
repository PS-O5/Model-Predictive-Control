#pragma once

#include <Eigen/Dense>
#include <unsupported/Eigen/MatrixFunctions>

// Conditionally apply hardware-specific memory attributes
#if defined(__arm__) || defined(__aarch64__)
    #define ITCM_CODE __attribute__((section(".itcm_text"), noinline))
    #define DTCM_DATA __attribute__((section(".dtcm_data")))
#else
    #define ITCM_CODE 
    #define DTCM_DATA 
#endif

class FGMSolver {
public:
    static constexpr int NX = 4;
    static constexpr int NU = 1;
    static constexpr int N = 40; // Prediction Horizon length

    FGMSolver(const Eigen::Matrix4d& Ac, const Eigen::Vector4d& Bc, 
              const Eigen::Matrix4d& Q, double R, 
              double Ts, double u_max);

    // Attribute applied to declaration
    ITCM_CODE double solve(const Eigen::Vector4d& x0, int max_iters);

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
