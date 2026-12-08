#include "oracle_demo.h"

void A(Db& dba) {
    const auto& positions = dba.Select(
        "SELECT DISTINCT YPOS FROM FCE.TRACK_MATERIAL1 ORDER BY YPOS ASC");
    for (auto ypos : positions) {
        dba.Update("UPDATE FCE.TRACK_MATERIAL1 SET TC_UP1 = NVL(TC_UP1, 0) + 1"
                   " WHERE YPOS = %lld", ypos);
    }
}

void B(Db& dba) {
    const auto& positions = dba.Select(
        "SELECT DISTINCT YPOS FROM FCE.TRACK_MATERIAL1 ORDER BY YPOS DESC");
    for (auto ypos : positions) {
        dba.Update("UPDATE FCE.TRACK_MATERIAL1 SET TC_UP1 = NVL(TC_UP1, 0) - 1"
                   " WHERE YPOS = %lld", ypos);
    }
}

int main(int argc, char** argv) {
    return Run(argc, argv, A, B);
}
