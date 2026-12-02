#include "wave_core.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

double wave_eval_at_time(double t_sec, WaveParams params) {
    return params.dc_offset +
           params.amp * sin(2.0 * M_PI * params.freq * t_sec + params.phase_rad);
}

double scope_eval_visible(double u,
                          double t_trigger,
                          double time_per_div,
                          int h_divs,
                          WaveParams params) {
    if (time_per_div <= 0.0 || h_divs <= 0) {
        return wave_eval_at_time(t_trigger + u, params);
    }
    double span_sec = time_per_div * (double)h_divs;
    double t_sec = t_trigger + u * span_sec;
    return wave_eval_at_time(t_sec, params);
}

int wave_find_rising_trigger(WaveParams params,
                             double start_time,
                             double end_time,
                             size_t search_samples,
                             double trigger_level,
                             double *out_trigger_time) {
    if (out_trigger_time == NULL || search_samples < 2 || end_time <= start_time) {
        return 0;
    }

    double prev_t = start_time;
    double prev_y = wave_eval_at_time(prev_t, params);

    for (size_t i = 1; i < search_samples; i++) {
        double alpha = (double)i / (double)(search_samples - 1);
        double curr_t = start_time + alpha * (end_time - start_time);
        double curr_y = wave_eval_at_time(curr_t, params);

        /* prev_y < trigger_level <= curr_y で立ち上がりエッジを検出 */
        if (prev_y < trigger_level && curr_y >= trigger_level) {
            double dy = curr_y - prev_y;
            double frac = (fabs(dy) > 1e-12) ? ((trigger_level - prev_y) / dy) : 0.0;
            if (frac < 0.0) frac = 0.0;
            if (frac > 1.0) frac = 1.0;
            *out_trigger_time = prev_t + frac * (curr_t - prev_t);
            return 1;
        }

        prev_t = curr_t;
        prev_y = curr_y;
    }

    return 0;
}

MatchResult scope_evaluate_match(WaveParams target,
                                 WaveParams player,
                                 ScopeConfig scope,
                                 size_t samples,
                                 double max_err_ref,
                                 double clear_threshold) {
    MatchResult res = {0.0, 0.0, 0};
    if (samples == 0 || max_err_ref <= 0.0) {
        return res;
    }

    double t_target = 0.0;
    double t_player = 0.0;
    double search_end = (scope.time_per_div > 0.0 && scope.h_divs > 0)
                            ? (scope.time_per_div * (double)scope.h_divs * 4.0)
                            : 4.0;

    /* 目標波形のトリガ点を基準にし、プレイヤー波形も同条件でトリガ同期して比較 */
    wave_find_rising_trigger(target, 0.0, search_end, 1000, scope.trigger_level, &t_target);
    wave_find_rising_trigger(player, 0.0, search_end, 1000, scope.trigger_level, &t_player);

    double err_sum = 0.0;
    if (samples == 1) {
        double yt = scope_eval_visible(0.0, t_target, scope.time_per_div, scope.h_divs, target);
        double yp = scope_eval_visible(0.0, t_player, scope.time_per_div, scope.h_divs, player);
        err_sum = fabs(yt - yp);
    } else {
        for (size_t i = 0; i < samples; i++) {
            double u = (double)i / (double)(samples - 1);
            double yt = scope_eval_visible(u, t_target, scope.time_per_div, scope.h_divs, target);
            double yp = scope_eval_visible(u, t_player, scope.time_per_div, scope.h_divs, player);
            err_sum += fabs(yt - yp);
        }
    }

    res.mae = err_sum / (double)samples;
    double rate = (1.0 - (res.mae / max_err_ref)) * 100.0;
    if (rate < 0.0) rate = 0.0;
    if (rate > 100.0) rate = 100.0;
    res.match_rate = rate;
    res.cleared = (res.match_rate >= clear_threshold) ? 1 : 0;
    return res;
}