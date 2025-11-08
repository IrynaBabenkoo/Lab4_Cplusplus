#include "OptimizedData.h"
#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <vector>
#include <stdexcept>
#include <string>
#include <numeric>  
#include <random>    

using namespace std;
using namespace lab_multithreading;

constexpr int TOTAL_OPERATIONS = 100000;

struct Cmd { string kind; int i = -1; int v = 0; };

vector<Cmd> load_commands(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) throw runtime_error("Cannot open " + filename);
    vector<Cmd> cmds;
    cmds.reserve(TOTAL_OPERATIONS);

    string command;
    int idx, val;
    while (file >> command) {
        if (command == "read") {
            file >> idx;
            cmds.push_back({ "read", idx, 0 });
        }
        else if (command == "write") {
            file >> idx >> val;
            cmds.push_back({ "write", idx, val });
        }
        else if (command == "string") {
            cmds.push_back({ "string", -1, 0 });
        }
    }
    return cmds;
}


void generate_actions_file(const string& filename, const vector<int>& weights) {
    vector<string> actions = {
        "read 0", "write 0 1", "read 1", "write 1 1",
        "read 2", "write 2 1", "string"
    };

    ofstream file(filename);
    if (!file.is_open())
        throw runtime_error("Cannot create " + filename);

    const int total_weight = accumulate(weights.begin(), weights.end(), 0);
    if (total_weight <= 0) throw runtime_error("Total weight must be > 0");

    vector<int> pref(weights.size());
    int sum = 0;
    for (size_t i = 0; i < weights.size(); ++i) {
        sum += weights[i];
        pref[i] = sum;
    }

    random_device rd;
    seed_seq seeds{ rd(), rd(), rd(), rd(), rd() };
    mt19937 gen(seeds);
    uniform_int_distribution<int> dist(0, total_weight - 1);

    for (int i = 0; i < TOTAL_OPERATIONS; ++i) {
        int r = dist(gen);
        size_t idx = 0;
        while (idx + 1 < pref.size() && r >= pref[idx]) ++idx;
        file << actions[idx] << "\n";
    }
    file.close();
}

void generate_actions_files(const string& base, const vector<int>& weights, int max_threads) {
    for (int t = 1; t <= max_threads; ++t) {
        string name = base.substr(0, base.find_last_of('.')) + "_t" + to_string(t) + ".txt";
        generate_actions_file(name, weights);
    }
}

void process_commands(OptimizedData& data, const vector<Cmd>& cmds) {
    for (const auto& c : cmds) {
        if (c.kind == "read") {
            data.get_field(c.i);
        }
        else if (c.kind == "write") {
            data.set_field(c.i, c.v);
        }
        else if (c.kind == "string") {
            (string)data;
        }
    }
}

void run_test(int num_threads, const string& base_filename) {
    OptimizedData data;
    vector<vector<Cmd>> per_thread_cmds;
    per_thread_cmds.reserve(num_threads);

    try {
        for (int t = 1; t <= num_threads; ++t) {
            string name = base_filename.substr(0, base_filename.find_last_of('.')) + "_t" + to_string(t) + ".txt";
            per_thread_cmds.emplace_back(load_commands(name));
        }
    }
    catch (const runtime_error& e) {
        cerr << "Error loading files for " << base_filename << ": " << e.what() << endl;
        return;
    }

    auto start_all = chrono::high_resolution_clock::now();
    vector<thread> threads;

    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back([&data, &per_thread_cmds, i] {
            process_commands(data, per_thread_cmds[i]);
            });
    }
    for (auto& t : threads) t.join();

    auto end_all = chrono::high_resolution_clock::now();
    auto total_ms = chrono::duration_cast<chrono::milliseconds>(end_all - start_all).count();

    cout << "Threads: " << num_threads
        << ", FileBase: " << base_filename
        << " -> Total Execution Time: " << total_ms << " ms\n";
}

int main() {
    cout << "Babenko Iryna, Variant 12\n";
    cout << "Total operations per file: " << TOTAL_OPERATIONS << "\n";
    cout << "Generating action files.\n";

    generate_actions_files("actions_A.txt", { 20, 5, 20, 5, 10, 20, 20 }, 3);
    generate_actions_files("actions_B.txt", { 14, 14, 14, 14, 14, 14, 16 }, 3);
    generate_actions_files("actions_C.txt", { 5, 15, 5, 15, 5, 15, 40 }, 3);

    cout << "\n-- Testing --\n";

    vector<int> num_threads = { 1, 2, 3 };
    vector<string> bases = { "actions_A.txt", "actions_B.txt", "actions_C.txt" };

    for (int num_t : num_threads)
        for (const string& base : bases)
            run_test(num_t, base);

    return 0;
}
