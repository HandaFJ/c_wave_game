#ifndef WAVE_CORE_H
#define WAVE_CORE_H

#include <stddef.h>

typedef struct {
    double amp;
    double freq;
    double dc_offset;
    double phase_rad;
} WaveParams;

typedef struct {
    double time_per_div;   /* 横1目盛りあたりの時間幅 [s/div] */
    double volt_per_div;   /* 縦1目盛りあたりの電圧幅 [V/div] */
    double trigger_level;  /* トリガ閾値 [V] */
    int h_divs;            /* 横グリッド分割数（例: 10） */
    int v_divs;            /* 縦グリッド分割数（例: 8） */
} ScopeConfig;

typedef struct {
    double mae;
    double match_rate;
    int cleared;
} MatchResult;

/* 指定した絶対時刻 t_sec における波形値を評価する */
double wave_eval_at_time(double t_sec, WaveParams params);

/* 画面表示用: トリガ基準時刻 t_trigger から横方向正規化位置 u (0.0〜1.0) の信号値を返す */
double scope_eval_visible(double u,
                          double t_trigger,
                          double time_per_div,
                          int h_divs,
                          WaveParams params);

/* サンプル配列 [0, total_duration] から立ち上がりエッジのトリガ時刻を探す。
   見つかった場合は 1 を返し *out_trigger_time に格納、未検出なら 0 を返す。 */
int wave_find_rising_trigger(WaveParams params,
                             double start_time,
                             double end_time,
                             size_t search_samples,
                             double trigger_level,
                             double *out_trigger_time);

/* 現在の ScopeConfig（Time/Div と Trigger）を反映した表示区間上で目標とプレイヤーを比較する */
MatchResult scope_evaluate_match(WaveParams target,
                                 WaveParams player,
                                 ScopeConfig scope,
                                 size_t samples,
                                 double max_err_ref,
                                 double clear_threshold);

#endif