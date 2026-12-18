#ifndef SCOREBOARDLAB_STUDENT_H
#define SCOREBOARDLAB_STUDENT_H

#include <string>

namespace sblab {

constexpr int MIN_SCORE = 0;
constexpr int MAX_SCORE = 100;
constexpr int SCORE_RANGE = MAX_SCORE - MIN_SCORE + 1; // 101 possible scores (0..100)

struct Student {
    std::string id;
    std::string name;
    int score = 0;
};

struct RankedStudent {
    Student student;
    int rank = 0;
};

} // namespace sblab

#endif // SCOREBOARDLAB_STUDENT_H
