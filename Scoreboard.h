#ifndef SCOREBOARDLAB_SCOREBOARD_H
#define SCOREBOARDLAB_SCOREBOARD_H

#include "FrequencyArray.h"
#include "SortingApproach.h"
#include "Student.h"

#include <cctype>
#include <cstddef>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace sblab {

class Scoreboard {
public:
    std::size_t size() const { return students_.size(); }
    bool empty() const { return students_.empty(); }
    const std::vector<Student>& students() const { return students_; }
    const FrequencyArray& frequencyArray() const { return freq_; }

    std::vector<int> scores() const {
        std::vector<int> out;
        out.reserve(students_.size());
        for (const auto& s : students_) out.push_back(s.score);
        return out;
    }

    void clear() {
        students_.clear();
        freq_.clear();
    }

    bool addStudent(const std::string& rawId, const std::string& rawName, int score,
                    std::string& msg) {
        std::string id = trim(rawId);
        std::string name = trim(rawName);
        if (id.empty()) {
            msg = "Student ID cannot be empty.";
            return false;
        }
        if (name.empty()) {
            msg = "Student name cannot be empty.";
            return false;
        }
        if (score < MIN_SCORE || score > MAX_SCORE) {
            msg = "Score must be between 0 and 100.";
            return false;
        }
        if (findIndex(id) != students_.size()) {
            msg = "Duplicate Student ID '" + id + "' is not allowed.";
            return false;
        }

        students_.push_back(Student{id, name, score});
        freq_.addScore(score);
        int rank = freq_.rankOfScore(score).value_or(0);
        msg = "Added '" + id + "' (" + name + ", score=" + std::to_string(score) +
              ", rank=" + std::to_string(rank) + ").";
        return true;
    }

    bool removeStudent(const std::string& rawId, std::string& msg) {
        std::string id = trim(rawId);
        if (id.empty()) {
            msg = "Student ID cannot be empty.";
            return false;
        }
        std::size_t idx = findIndex(id);
        if (idx == students_.size()) {
            msg = "Student ID '" + id + "' not found.";
            return false;
        }
        int oldScore = students_[idx].score;
        students_.erase(students_.begin() + static_cast<std::ptrdiff_t>(idx));
        freq_.removeScore(oldScore);
        msg = "Removed student '" + id + "' (score=" + std::to_string(oldScore) + ").";
        return true;
    }

    bool updateScore(const std::string& rawId, int newScore, std::string& msg) {
        std::string id = trim(rawId);
        if (id.empty()) {
            msg = "Student ID cannot be empty.";
            return false;
        }
        if (newScore < MIN_SCORE || newScore > MAX_SCORE) {
            msg = "Score must be between 0 and 100.";
            return false;
        }
        std::size_t idx = findIndex(id);
        if (idx == students_.size()) {
            msg = "Student ID '" + id + "' not found.";
            return false;
        }
        int oldScore = students_[idx].score;
        int oldRank = freq_.rankOfScore(oldScore).value_or(0);
        students_[idx].score = newScore;
        freq_.updateScore(oldScore, newScore);
        int newRank = freq_.rankOfScore(newScore).value_or(0);
        msg = "Updated '" + id + "': " + std::to_string(oldScore) + " -> " +
              std::to_string(newScore) + " (rank " + std::to_string(oldRank) + " -> " +
              std::to_string(newRank) + ").";
        return true;
    }

    const Student* findById(const std::string& rawId) const {
        std::size_t idx = findIndex(trim(rawId));
        return (idx == students_.size()) ? nullptr : &students_[idx];
    }

    std::optional<int> kthSmallest(std::size_t k) const { return freq_.kthSmallest(k); }
    std::optional<int> kthLargest(std::size_t k) const { return freq_.kthLargest(k); }
    std::optional<int> rankOfScore(int score) const { return freq_.rankOfScore(score); }

    std::vector<RankedStudent> leaderboard() const {
        return SortingApproach::buildLeaderboard(students_);
    }

    std::vector<RankedStudent> topKStudents(std::size_t k) const {
        if (k == 0 || k > students_.size()) return {};
        auto board = leaderboard();
        board.resize(k);
        return board;
    }

    static std::string normalizePath(std::string path) {
        path = trim(path);
        if (path.size() >= 2 &&
            ((path.front() == '"' && path.back() == '"') ||
             (path.front() == '\'' && path.back() == '\''))) {
            path = path.substr(1, path.size() - 2);
        }
        // Unescape "\ " from drag-and-drop paths in macOS/Linux terminals
        std::string unescaped;
        unescaped.reserve(path.size());
        for (std::size_t i = 0; i < path.size(); ++i) {
            if (path[i] == '\\' && i + 1 < path.size() && path[i + 1] == ' ') {
                unescaped.push_back(' ');
                ++i;
            } else {
                unescaped.push_back(path[i]);
            }
        }
        return unescaped;
    }

    bool importCSV(const std::string& rawFilepath, std::string& msg) {
        std::string filepath = normalizePath(rawFilepath);
        std::ifstream fin(filepath);
        if (!fin.is_open() && filepath.find('/') == std::string::npos &&
            filepath.find('\\') == std::string::npos) {
            std::string fallback = "data/" + filepath;
            fin.open(fallback);
            if (fin.is_open()) filepath = fallback;
        }
        if (!fin.is_open()) {
            msg = "Could not open CSV file: " + filepath;
            return false;
        }
        clear();
        std::string line;
        std::size_t loaded = 0;
        std::size_t skipped = 0;
        bool checkedHeader = false;

        while (std::getline(fin, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (trim(line).empty()) continue;

            std::stringstream ss(line);
            std::string id, name, scoreStr;
            if (!std::getline(ss, id, ',') || !std::getline(ss, name, ',') ||
                !std::getline(ss, scoreStr)) {
                ++skipped;
                continue;
            }
            id = trim(id);
            name = trim(name);
            scoreStr = trim(scoreStr);

            if (!checkedHeader) {
                checkedHeader = true;
                if ((id == "id" || id == "ID") && (scoreStr == "score" || scoreStr == "SCORE")) {
                    continue;
                }
            }

            try {
                std::size_t pos = 0;
                int score = std::stoi(scoreStr, &pos);
                std::string dummy;
                if (pos != scoreStr.size() || !addStudent(id, name, score, dummy)) {
                    ++skipped;
                } else {
                    ++loaded;
                }
            } catch (...) {
                ++skipped;
            }
        }
        msg = "Loaded " + std::to_string(loaded) + " student(s) (skipped " +
              std::to_string(skipped) + " line(s)).";
        return true;
    }

    bool exportCSV(const std::string& filepath) const {
        std::ofstream fout(filepath);
        if (!fout.is_open()) return false;
        fout << "id,name,score\n";
        for (const auto& s : students_) {
            fout << s.id << "," << s.name << "," << s.score << "\n";
        }
        return fout.good();
    }

private:
    std::vector<Student> students_;
    FrequencyArray freq_;

    std::size_t findIndex(const std::string& id) const {
        for (std::size_t i = 0; i < students_.size(); ++i) {
            if (students_[i].id == id) return i;
        }
        return students_.size();
    }

    static std::string trim(const std::string& s) {
        std::size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
        std::size_t end = s.size();
        while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
        return s.substr(start, end - start);
    }
};

} // namespace sblab

#endif // SCOREBOARDLAB_SCOREBOARD_H
