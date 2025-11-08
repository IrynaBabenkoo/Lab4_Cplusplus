#pragma once
#include <vector>
#include <string>
#include <sstream>
#include <shared_mutex> 
#include <mutex>        
#include <array>
#include <stdexcept>

using namespace std; 

namespace lab_multithreading {

    class OptimizedData {
    private:
        static constexpr int FIELD_COUNT = 3;
        vector<int> fields;
        mutable vector<shared_mutex> field_mutexes;

    public:
        OptimizedData() : fields(FIELD_COUNT, 0), field_mutexes(FIELD_COUNT) {}

        OptimizedData(const OptimizedData&) = delete;
        OptimizedData& operator=(const OptimizedData&) = delete;

        int get_field(int index) const {
            if (index < 0 || index >= FIELD_COUNT) throw out_of_range("Invalid field index");
            shared_lock<shared_mutex> lock(field_mutexes[index]);
            return fields[index];
        }

        void set_field(int index, int value) {
            if (index < 0 || index >= FIELD_COUNT) throw out_of_range("Invalid field index");
            lock_guard<shared_mutex> lock(field_mutexes[index]);
            fields[index] = value;
        }

        operator string() const {
            array<int, FIELD_COUNT> snap{};
            {
                scoped_lock g(field_mutexes[0], field_mutexes[1], field_mutexes[2]);
                for (int i = 0; i < FIELD_COUNT; ++i)
                    snap[i] = fields[i];
            }
            ostringstream oss;
            oss << "Fields: ";
            for (int i = 0; i < FIELD_COUNT; ++i) {
                oss << "Field " << i << "=" << snap[i] << (i < FIELD_COUNT - 1 ? ", " : "");
            }
            return oss.str();
        }
    };

}

