#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iomanip>

double calcular_percentil(const std::vector<int>& sorted_data, double p) {
    size_t n = sorted_data.size();
    double pos = (p / 100.0) * static_cast<double>(n - 1);
    size_t idx_low = static_cast<size_t>(std::floor(pos));
    size_t idx_high = static_cast<size_t>(std::ceil(pos));
    double frac = pos - static_cast<double>(idx_low);
    return static_cast<double>(sorted_data[idx_low]) +
           frac * static_cast<double>(sorted_data[idx_high] - sorted_data[idx_low]);
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    char processor_name[MPI_MAX_PROCESSOR_NAME];
    int name_len = 0;
    MPI_Get_processor_name(processor_name, &name_len);

    std::vector<int> full_data;
    int total_n = 0;

    if (rank == 0) {
        std::ifstream in("datos.txt");
        if (!in) {
            std::cerr << "No se pudo abrir datos.txt en rank 0\n";
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        full_data.reserve(12000000);
        int val;
        while (in >> val) {
            full_data.push_back(val);
        }
        in.close();
        total_n = static_cast<int>(full_data.size());
    }

    MPI_Bcast(&total_n, 1, MPI_INT, 0, MPI_COMM_WORLD);

    std::vector<int> sendcounts(size, 0), displs(size, 0);
    int base = total_n / size;
    int rem = total_n % size;
    int offset = 0;
    for (int i = 0; i < size; ++i) {
        sendcounts[i] = base + (i < rem ? 1 : 0);
        displs[i] = offset;
        offset += sendcounts[i];
    }

    std::vector<int> local_data(static_cast<size_t>(sendcounts[rank]));

    MPI_Barrier(MPI_COMM_WORLD);
    // --- INICIO MEDICION DE PROCESAMIENTO ---
    double t_start = MPI_Wtime();

    MPI_Scatterv(rank == 0 ? full_data.data() : nullptr,
                 sendcounts.data(), displs.data(), MPI_INT,
                 local_data.data(), sendcounts[rank], MPI_INT,
                 0, MPI_COMM_WORLD);

    std::sort(local_data.begin(), local_data.end());

    std::vector<int> gathered;
    if (rank == 0) {
        gathered.resize(static_cast<size_t>(total_n));
    }

    MPI_Gatherv(local_data.data(), sendcounts[rank], MPI_INT,
                rank == 0 ? gathered.data() : nullptr,
                sendcounts.data(), displs.data(), MPI_INT,
                0, MPI_COMM_WORLD);

    if (rank == 0) {
        for (int i = 1; i < size; ++i) {
            size_t mid = static_cast<size_t>(displs[i]);
            size_t end = mid + static_cast<size_t>(sendcounts[i]);
            std::inplace_merge(gathered.begin(),
                               gathered.begin() + static_cast<std::ptrdiff_t>(mid),
                               gathered.begin() + static_cast<std::ptrdiff_t>(end));
        }
    }

    double t_end = MPI_Wtime();
    // --- FIN MEDICION DE PROCESAMIENTO ---

    double local_elapsed = t_end - t_start;
    double max_elapsed = 0.0;
    MPI_Reduce(&local_elapsed, &max_elapsed, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    std::cout << "[Rank " << rank << " en nodo: " << processor_name
              << "] Elementos locales: " << sendcounts[rank] << "\n";

    if (rank == 0) {
        double p10 = calcular_percentil(gathered, 10.0);
        double p25 = calcular_percentil(gathered, 25.0);
        double p50 = calcular_percentil(gathered, 50.0);
        double p75 = calcular_percentil(gathered, 75.0);
        double p90 = calcular_percentil(gathered, 90.0);
        double p95 = calcular_percentil(gathered, 95.0);

        double q1 = p25;
        double q2 = p50;
        double q3 = p75;
        double ric = q3 - q1;

        std::cout << std::fixed << std::setprecision(4);
        std::cout << "\n=== RESULTADOS GLOBALES (MPI - " << size << " NODOS) ===\n";
        std::cout << "Total elementos: " << total_n << "\n";
        std::cout << "P10: " << p10 << " | P25: " << p25 << " | P50: " << p50 << "\n";
        std::cout << "P75: " << p75 << " | P90: " << p90 << " | P95: " << p95 << "\n";
        std::cout << "Q1: " << q1 << " | Q2: " << q2 << " | Q3: " << q3 << "\n";
        std::cout << "RIC (Q3 - Q1): " << ric << "\n";
        std::cout << "Tiempo de procesamiento MPI (s): " << max_elapsed << "\n";
    }

    MPI_Finalize();
    return 0;
}