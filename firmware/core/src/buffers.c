#include "buffers.h"

/* 0~50 ℃, 5 ℃ 간격, ×0.01 pH. 참고값 — 실제 구매 표준액 라벨로 확정할 것. */
enum { BT_PHTH = 0, BT_PHOS, BT_TECH700, BT_BORAX, BT_CARB, BT_COUNT };

static const int16_t tbl[BT_COUNT][11] = {
    /* 0    5    10   15   20   25   30   35   40   45   50 */
    {400, 400, 400, 400, 400, 401, 401, 402, 403, 404, 406},       /* 프탈산 4.01/4.00 */
    {698, 695, 692, 690, 688, 686, 685, 684, 684, 683, 683},       /* 인산 6.86 */
    {712, 709, 706, 704, 702, 700, 699, 698, 697, 697, 697},       /* 상업용 7.00 */
    {946, 939, 933, 927, 922, 918, 914, 910, 907, 904, 901},       /* 붕산 9.18 */
    {1032, 1025, 1018, 1012, 1006, 1001, 997, 993, 989, 986, 983}, /* 탄산 10.01 */
};

static int buffer_type(uint16_t set, int point)
{
    if (point == 2) {
        return BT_PHTH;
    }
    if (set == 0) {
        return point == 1 ? BT_TECH700 : BT_CARB;
    }
    return point == 1 ? BT_PHOS : BT_BORAX;
}

float buffer_nominal(uint16_t set, int point)
{
    static const float nom[2][3] = {{7.00f, 4.01f, 10.01f}, {6.86f, 4.00f, 9.18f}};
    if (set > 1 || point < 1 || point > 3) {
        return 7.0f;
    }
    return nom[set][point - 1];
}

static float table_at(int type, float t)
{
    if (t <= 0.0f) {
        return tbl[type][0] / 100.0f;
    }
    if (t >= 50.0f) {
        return tbl[type][10] / 100.0f;
    }
    int i = (int)(t / 5.0f);
    float f = (t - (float)i * 5.0f) / 5.0f;
    float a = tbl[type][i] / 100.0f;
    float b = tbl[type][i + 1] / 100.0f;
    return a + (b - a) * f;
}

float buffer_value(uint16_t set, int point, float temp_c, int temp_comp)
{
    float nominal = buffer_nominal(set, point);
    if (!temp_comp) {
        return nominal;
    }
    int type = buffer_type(set, point);
    return nominal + (table_at(type, temp_c) - table_at(type, 25.0f));
}
