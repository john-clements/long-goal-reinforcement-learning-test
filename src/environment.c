#include "stdio.h"
#include "stdint.h"
#include "stdlib.h"
#include "string.h"
#include "time.h"

#include "main.h"


#define CORE_MAX        12
#define CORE_MIN        1
#define CORE_WAKE_TH    1
#define CORE_SLEEP_TH   8

#define MAX_POWER       (instantaneous_power(frequency_list[FREQUENCY_CNT - 1], CORE_MAX))

const uint64_t frequency_list[] = {
    2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18
};

#define FREQUENCY_CNT (sizeof(frequency_list)/sizeof(uint64_t))

uint64_t instantaneous_power(uint64_t frequency, uint64_t cores)
{
    return frequency*frequency*cores + cores*cores*cores;
}

uint64_t environment_instantaneous_power(test_env* env)
{
    return instantaneous_power(env->frequency, env->online_cores);
}

void inject_energy(test_env* env, uint64_t power)
{
    env->total_energy = env->total_energy + power;
}

void check_wake_core(test_env* env)
{
    int rnd_val = rand() % (frequency_list[env->frequency_idx] + 3);

    if (rnd_val >= frequency_list[CORE_SLEEP_TH])
        env->online_cores--;
    else if (rnd_val <= frequency_list[CORE_WAKE_TH])
        env->online_cores++;

    if (env->online_cores > CORE_MAX)
        env->online_cores = CORE_MAX;
    else if (env->online_cores < CORE_MIN)
        env->online_cores = CORE_MIN;
}

uint64_t environment_get_max_cores()
{
    return CORE_MAX;
}

uint64_t environment_get_max_frequency()
{
    return frequency_list[FREQUENCY_CNT - 1];
}

uint64_t environment_get_max_power()
{
    return MAX_POWER;
}

uint64_t environemnt_get_frequency(test_env* env)
{
    return env->frequency;
}

uint64_t environemnt_get_online_cores(test_env* env)
{
    return env->online_cores;
}

uint64_t environment_get_total_energy(test_env* env)
{
    return env->total_energy;
}

void environment_scale_frequency(test_env* env, int scale)
{
    env->frequency_idx = env->frequency_idx + scale;

    if (env->frequency_idx < 0)
        env->frequency_idx = 0;
    else if (env->frequency_idx >= FREQUENCY_CNT)
        env->frequency_idx = FREQUENCY_CNT - 1;

    env->frequency = frequency_list[env->frequency_idx];
}

uint64_t environment_step(test_env* env)
{
    check_wake_core(env);

    uint64_t power = environment_instantaneous_power(env);

    inject_energy(env, power);

    return power;
}

void environment_dump_power_matrix()
{
    printf("           |");
    for (int i = CORE_MIN; i <= CORE_MAX; i++)
        printf("%10d |", i);
    printf("\n");

    for (int i = CORE_MIN; i <= CORE_MAX; i++)
        for (int k = 0; k < 13; k++)
            printf("-");
    printf("\n");

    for (int f_idx = 0; f_idx < FREQUENCY_CNT; f_idx++)
    {
        printf("%10lu |", frequency_list[f_idx]);
        for (int i = CORE_MIN; i <= CORE_MAX; i++)
            printf("%10lu |", instantaneous_power(frequency_list[f_idx], i));
        printf("\n");
    }
}

void environment_init(test_env* env)
{
    // ASSUME SEED HAS BEEN SET
    //srand(time(NULL));

    env->frequency_idx = FREQUENCY_CNT - 1;
    env->frequency     = frequency_list[env->frequency_idx];

    env->total_energy  = 0;
    env->online_cores  = CORE_MIN;
}

void environment_random_set(test_env* env)
{
    env->frequency_idx = FREQUENCY_CNT - 1;
    env->frequency_idx = rand() % FREQUENCY_CNT;
    env->frequency     = frequency_list[env->frequency_idx];

    env->total_energy  = 0;
    env->online_cores  =  (rand() % (CORE_MAX - CORE_MIN + 1)) + CORE_MIN;
}