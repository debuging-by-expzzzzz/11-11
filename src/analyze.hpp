#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// Статистика куба из рейтовых уровней: только числа, куски уровней не копируются
struct Stats {
    std::vector<int> groups; // сколько шипов подряд
    std::vector<int> gaps;   // свободные клетки между группами шипов
    int levels = 0;

    bool ok() const { return groups.size() >= 20 && gaps.size() >= 10; }
    static int pick(std::vector<int> v, double part) {
        std::sort(v.begin(), v.end());
        return v[static_cast<size_t>((v.size() - 1) * part)];
    }
};

inline bool isSpike(int id) { return id == 8 || id == 39 || id == 103 || id == 392; }
inline bool isModePortal(int id) {
    return id == 12 || id == 13 || id == 47 || id == 111 || id == 660 || id == 745 || id == 1331 || id == 1933;
}

inline void analyzeLevel(std::string const& data, Stats& st) {
    struct Obj { int id; double x, y; };
    std::vector<Obj> objs;
    std::istringstream in(data);
    for (std::string chunk; std::getline(in, chunk, ';');) {
        std::istringstream fields(chunk);
        Obj o{0, 0, 0};
        for (std::string k, v; std::getline(fields, k, ',') && std::getline(fields, v, ',');) {
            if (k == "1") o.id = std::atoi(v.c_str());
            else if (k == "2") o.x = std::atof(v.c_str());
            else if (k == "3") o.y = std::atof(v.c_str());
        }
        if (isSpike(o.id) || isModePortal(o.id)) objs.push_back(o);
    }
    std::sort(objs.begin(), objs.end(), [](Obj const& a, Obj const& b) { return a.x < b.x; });

    bool cube = true;
    std::map<long, std::vector<double>> rows; // шипы куба по высоте
    for (auto const& o : objs) {
        if (isModePortal(o.id)) cube = o.id == 12;
        else if (cube) rows[std::lround(o.y / 30.0)].push_back(o.x);
    }
    for (auto const& [row, xs] : rows) {
        int size = 1;
        for (size_t i = 1; i < xs.size(); i++) {
            double d = xs[i] - xs[i - 1];
            if (d < 1.0) continue; // дубликат на том же месте
            if (d <= 33.0) { size++; continue; }
            st.groups.push_back(size);
            int gap = static_cast<int>(std::lround(d / 30.0)) - 1;
            if (gap <= 12) st.gaps.push_back(gap);
            size = 1;
        }
        st.groups.push_back(size);
    }
    st.levels++;
}
