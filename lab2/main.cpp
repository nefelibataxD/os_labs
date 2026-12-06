#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <pthread.h>
#include <random>
#include <cstdlib>

using namespace std;

struct ThreadData {
    const vector<vector<int>>* src;
    vector<vector<int>>* dst;
    int start_row;
    int end_row;
    int window_size;
    int cols;
};

void* median_filter_thread(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    int half = data->window_size / 2;
    int window_area = data->window_size * data->window_size;
    vector<int> window(window_area);

    for (int i = data->start_row; i < data->end_row; ++i) {
        for (int j = half; j < data->cols - half; ++j) {
            int idx = 0;
            for (int wi = -half; wi <= half; ++wi) {
                for (int wj = -half; wj <= half; ++wj) {
                    window[idx++] = (*data->src)[i + wi][j + wj];
                }
            }
            sort(window.begin(), window.end());
            (*data->dst)[i][j] = window[window_area / 2];
        }
    }
    return nullptr;
}

void sequential_filter(vector<vector<int>>& matrix, int K, int W) {
    int rows = matrix.size();
    int cols = matrix[0].size();
    int half = W / 2;
    int window_area = W * W;
    vector<int> window(window_area);

    for (int k = 0; k < K; ++k) {
        vector<vector<int>> temp = matrix;
        for (int i = half; i < rows - half; ++i) {
            for (int j = half; j < cols - half; ++j) {
                int idx = 0;
                for (int wi = -half; wi <= half; ++wi) {
                    for (int wj = -half; wj <= half; ++wj) {
                        window[idx++] = matrix[i + wi][j + wj];
                    }
                }
                sort(window.begin(), window.end());
                temp[i][j] = window[window_area / 2];
            }
        }
        matrix = temp;
    }
}

void parallel_filter(vector<vector<int>>& matrix, int K, int W, int num_threads) {
    int rows = matrix.size();
    int cols = matrix[0].size();
    int half = W / 2;

    for (int k = 0; k < K; ++k) {
        vector<vector<int>> temp = matrix;
        vector<pthread_t> threads(num_threads);
        vector<ThreadData> thread_data(num_threads);
        
        int rows_per_thread = (rows - 2 * half) / num_threads;
        int remainder = (rows - 2 * half) % num_threads;
        int current_row = half;

        for (int t = 0; t < num_threads; ++t) {
            int rows_for_this = rows_per_thread + (t < remainder ? 1 : 0);
            
            thread_data[t].src = &matrix;
            thread_data[t].dst = &temp;
            thread_data[t].start_row = current_row;
            thread_data[t].end_row = current_row + rows_for_this;
            thread_data[t].window_size = W;
            thread_data[t].cols = cols;
            
            current_row += rows_for_this;
            
            pthread_create(&threads[t], nullptr, median_filter_thread, &thread_data[t]);
        }

        for (int t = 0; t < num_threads; ++t) {
            pthread_join(threads[t], nullptr);
        }
        matrix = temp;
    }
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        cout << "Usage: " << argv[0] << " <MatrixSize> <WindowSize> <K> <Threads>" << endl;
        return 1;
    }

    int N = atoi(argv[1]);
    int W = atoi(argv[2]);
    int K = atoi(argv[3]);
    int T = atoi(argv[4]);

    vector<vector<int>> matrix(N, vector<int>(N));
    mt19937 rng(42);
    uniform_int_distribution<int> dist(0, 255);
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            matrix[i][j] = dist(rng);

    cout << "Matrix: " << N << "x" << N << ", Window: " << W << "x" << W << ", K=" << K << endl;

    auto start_seq = chrono::high_resolution_clock::now();
    sequential_filter(matrix, K, W);
    auto end_seq = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> time_seq = end_seq - start_seq;
    cout << "Sequential Time: " << time_seq.count() << " ms" << endl;

    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            matrix[i][j] = dist(rng);

    auto start_par = chrono::high_resolution_clock::now();
    parallel_filter(matrix, K, W, T);
    auto end_par = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> time_par = end_par - start_par;
    cout << "Parallel Time (" << T << " threads): " << time_par.count() << " ms" << endl;

    double speedup = time_seq.count() / time_par.count();
    double efficiency = speedup / T;

    cout << "Speedup: " << speedup << endl;
    cout << "Efficiency: " << efficiency << endl;

    return 0;
}