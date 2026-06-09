#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "fgm_solver.hxx"

// External symbols from the linker script
extern "C" {
    extern uint32_t _sitcm_text, _eitcm_text, _sitcm_text_load;
    extern uint32_t _sdtcm_data, _edtcm_data, _sdtcm_data_load;
}

// Cortex-M7 DWT Registers
#define DEMCR           (*(volatile uint32_t*)0xE000EDFC)
#define DWT_CTRL        (*(volatile uint32_t*)0xE0001000)
#define DWT_CYCCNT      (*(volatile uint32_t*)0xE0001004)
#define DWT_LAR         (*(volatile uint32_t*)0xE0001FB0)
#define DEMCR_TRCENA    0x01000000
#define DWT_LAR_UNLOCK  0xC5ACCE55
#define DWT_CTRL_CYCEN  0x00000001

// --- PHYSICS & TUNING PARAMETERS ---
const double m_r = 0.05;
const double I_1 = 0.02;
const double I_w = 0.001;
const double g   = 9.81;

// Define continuous-time matrices globally
static const Eigen::Matrix4d Ac = (Eigen::Matrix4d() << 
    0, 1, 0, 0,
    (m_r * g) / I_1, 0, 0, 0,
    0, 0, 0, 1,
    -(m_r * g) / I_1, 0, 0, 0).finished();

static const Eigen::Vector4d Bc = (Eigen::Vector4d() << 
    0,
    -1.0 / I_1,
    0,
    (1.0 / I_w) + (1.0 / I_1)).finished();

static const Eigen::Matrix4d Q = (Eigen::Matrix4d() << 
    200.0, 0, 0, 0,
    0, 20.0, 0, 0,
    0, 0, 0.0, 0,
    0, 0, 0, 0.1).finished();

const double R = 0.1;
const double Ts = 0.01;
const double u_max = 0.5;

// --- MPC SOLVER ALLOCATION ---
// Force the massive Eigen matrices into the 0x20000000 DTCM address space
DTCM_DATA FGMSolver solver(Ac, Bc, Q, R, Ts, u_max);

void TCM_Init() {
    // Copy ITCM Code from Flash to RAM
    uint32_t* src = &_sitcm_text_load;
    uint32_t* dst = &_sitcm_text;
    while (dst < &_eitcm_text) { *dst++ = *src++; }

    // Copy DTCM Data from Flash to RAM
    src = &_sdtcm_data_load;
    dst = &_sdtcm_data;
    while (dst < &_edtcm_data) { *dst++ = *src++; }
}

void DWT_Init() {
    DEMCR |= DEMCR_TRCENA;        // Enable CoreSight Trace
    DWT_LAR = DWT_LAR_UNLOCK;     // Unlock DWT registers (required for Cortex-M7)
    DWT_CYCCNT = 0;               // Reset Counter
    DWT_CTRL |= DWT_CTRL_CYCEN;   // Enable Counter
}

float get_random_kick() {
    return ((static_cast<float>(rand()) / RAND_MAX) * 1.046f) - 0.523f; // +/- 30 deg
}

int main(void) {
    // 1. Load TCM and init cycle counter
    TCM_Init();
    DWT_Init();
    
    printf("iter,cycles\r\n");

    // 2. The Phase 2 Stress Test
    for (int i = 0; i < 10000; i++) {
        Eigen::Vector4d x0;
        x0 << get_random_kick(), 0.0, 0.0, 0.0;
        
        uint32_t start = DWT_CYCCNT;
        
        // Volatile cast prevents -O3 from optimizing the solver away
        volatile double u = solver.solve(x0, 100); 
        (void)u; // Suppress unused variable warning cleanly
        
        uint32_t end = DWT_CYCCNT;
        
        printf("%d,%lu\r\n", i, end - start);
    }
    
    while (1) {}
}
