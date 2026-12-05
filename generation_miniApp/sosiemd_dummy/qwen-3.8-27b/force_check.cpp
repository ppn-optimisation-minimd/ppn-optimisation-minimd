// Gold-standard check: compare computeForces() against O(N^2) brute force.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define private public  // reach internals for the test only
#include "Simulation.h"
#include "Simulation.cpp"
#undef private

static double mind(double d, double L){ return d - L*std::round(d/L); }

int main(int argc, char** argv) {
    int s = (argc > 1) ? atoi(argv[1]) : 4;
    Params p; p.nx = p.ny = p.nz = s; p.nsteps = 0; p.dt = 0.005;
    p.rc = 2.5; p.skin = 0.3; p.density = 0.8442; p.T0 = 1.44; p.epsilon = 1.0; p.sigma = 1.0;
    Simulation sim(p);
    sim.initialize();
    sim.buildNeighborList();
    sim.computeForces();

    const int N = sim.natoms();
    const double Lx = sim.Lx, Ly = sim.Ly, Lz = sim.Lz;
    const double rc2 = p.rc * p.rc;
    std::vector<double> bx(N), by(N), bz(N);
    double maxerr = 0.0;
    for (int i = 0; i < N; ++i) {
        double fx = 0, fy = 0, fz = 0;
        for (int j = 0; j < N; ++j) {
            if (j == i) continue;
            const double dx = mind(sim.pos[i].x - sim.pos[j].x, Lx);
            const double dy = mind(sim.pos[i].y - sim.pos[j].y, Ly);
            const double dz = mind(sim.pos[i].z - sim.pos[j].z, Lz);
            const double r2 = dx*dx + dy*dy + dz*dz;
            if (r2 >= rc2 || r2 <= 0) continue;
            const double inv2 = 1.0/r2;
            const double s2 = p.sigma*p.sigma*inv2;
            const double s6 = s2*s2*s2;
            const double s12 = s6*s6;
            const double fsc = 24.0*p.epsilon*(2.0*s12 - s6)*inv2;
            fx += fsc*dx; fy += fsc*dy; fz += fsc*dz;
        }
        bx[i]=fx; by[i]=fy; bz[i]=fz;
        maxerr = std::fmax(maxerr, std::fabs(sim.force[i].x-fx));
        maxerr = std::fmax(maxerr, std::fabs(sim.force[i].y-fy));
        maxerr = std::fmax(maxerr, std::fabs(sim.force[i].z-fz));
    }
    // Brute-force U
    double U=0;
    for (int i=0;i<N;++i) for (int j=0;j<N;++j) if (j>i) {
        const double dx=mind(sim.pos[i].x-sim.pos[j].x,Lx), dy=mind(sim.pos[i].y-sim.pos[j].y,Ly), dz=mind(sim.pos[i].z-sim.pos[j].z,Lz);
        const double r2=dx*dx+dy*dy+dz*dz; if(r2>=rc2||r2<=0)continue;
        const double inv2=1.0/r2; const double s2=p.sigma*p.sigma*inv2; const double s6=s2*s2*s2; const double s12=s6*s6;
        U += 4.0*p.epsilon*(s12-s6);
    }
    const double relU = std::fabs(sim.Utotal - U) / std::fabs(U);
    printf("s=%d  N=%d  max|F_list - F_brute| = %.3e   U_list=%.6f  U_brute=%.6f  rel_dU=%.3e\n",
           s, N, maxerr, sim.Utotal, U, relU);
    return (maxerr < 1e-10 && relU < 1e-10) ? 0 : 1;
}
