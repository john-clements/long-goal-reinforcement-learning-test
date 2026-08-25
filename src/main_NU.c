#include "stdio.h"
#include "stdint.h"
#include "stdlib.h"
#include "string.h"
#include "pthread.h"

#include "main.h"
#include "ddpg.h"

#define TABLE_WIDTH     16
#define DIVIDER_WIDTH   64

#define DIVIDER(str)        print_divider((str), DIVIDER_WIDTH)
#define TABLE(data, size)   print_mem_table(data, size, TABLE_WIDTH)

// Prints divider line
void print_divider(char* title, uint8_t wall_len)
{
    uint32_t    i           = 0;
    uint8_t     title_len   = 0xFF;

    if (title == NULL) 
        title = "";

    do 
    {
        title_len++;
    } while ((title[title_len] != '\0') || (title_len>= 0xFF));

    for (i = 0; i < ((wall_len >> 1) - ((title_len+2) >>1)); i++)
        printf("-");

    if (title == "")
        printf("--");
    else
        printf(" %s ", title);

    for (i = 0; i < ((wall_len >> 1) - ((title_len+2) >>1)); i++)
        printf("-");

    if (!(title_len % 2))
        printf("-");

    printf("\n");
}

// Print the byte contents at a memory address in a table format
void print_mem_table(uint8_t* mem,
                     uint32_t mem_size,
                     uint32_t line_width)
{
    printf("\n  TABLE  |");

    for (int i = 0; i < line_width; i++)
        printf(" %02X", i);

    printf("\n---------|");

    for (int i = 0; i < line_width; i++)
        printf("---");

    printf("\n%08X | ", 0);

    for (int i = 0; i < mem_size; i++)
    {
        printf("%02X ", mem[i]);
        if ((i+1)%line_width == 0)
            printf("\n%08X | ",i+1);
    }

    printf("\n");
}

void print_c_byte_array(uint8_t* mem,
                        uint32_t mem_size,
                        uint32_t line_width)
{
    printf("{\n    ");

    for (int i = 0; i < mem_size; i++)
    {
        // If end of line
        if ((i+1)%line_width == 0)
        {
            // If not last line
            if (i+1 != mem_size)
                printf("0x%02X,\n    ", mem[i]);
            else
                printf("0x%02X\n", mem[i]);
        }
        else if (i+1 == mem_size)
            printf("0x%02X\n", mem[i]);
        else
            printf("0x%02X, ", mem[i]);
    }

    printf("}\n");
}

void environment_step_dump(test_env* env)
{
    printf("%5lu %3lu %2lu %lu\n",
           environment_step(env),
           environemnt_get_frequency(env),
           environemnt_get_online_cores(env),
           environment_get_total_energy(env));
}

#define POS_OFFSET(x) (((x) + 1.0f) / 2.0f)

void lgrl_reward(float* reward, float* state, float* action, float* state_constants)
{
/*
    if (state[1] >= POS_OFFSET(state_constants[0]))
        reward[0] = state[0] - POS_OFFSET(state_constants[1]);
    else
        reward[0] = POS_OFFSET(state_constants[2]) - state[0];
*/

    reward[0] = -(state_constants[0]*state[0] + state_constants[1]*state[1]) * (state_constants[0]*state[0] + state_constants[1]*state[1]) / 4;
}

float lgrl_state(test_env* env, float* state, uint64_t power)
{
    uint64_t raw_state[STATE_SIZE] = {0};

    raw_state[0] = environemnt_get_frequency(env);
    raw_state[1] = environemnt_get_online_cores(env);

    // Normalized state
    state[0] = (float)raw_state[0] / (float)environment_get_max_frequency();
    state[1] = (float)raw_state[1] / (float)environment_get_max_cores();
}

void process_action(test_env* env, float* action)
{
    if (action[0] > 0.33)
        environment_scale_frequency(env, 1);
    else if (action[0] < -0.33)
        environment_scale_frequency(env, -1);
/*
    if (action[0] >= 0.0f)
        environment_scale_frequency(env, 1);
    else if (action[0] < 0.0f)
        environment_scale_frequency(env, -1);
*/
}

void print_float_vector(float* vector, int vector_size)
{
    printf("[");
    for (int i = 0; i < vector_size - 1; i++)
        printf("%+.3f ", vector[i]);
    printf("%+.3f]", vector[vector_size - 1]);
}

void print_int_vector(int* vector, int vector_size)
{
    printf("[");
    for (int i = 0; i < vector_size - 1; i++)
        printf("%d ", vector[i]);
    printf("%d]", vector[vector_size - 1]);
}

int q_table_idx_avg(int q_table_idx[Q_TABLE_HISTORY_SIZE], int q_table_visits)
{
    int avg = 0;

    if (q_table_visits > Q_TABLE_HISTORY_SIZE)
        q_table_visits = Q_TABLE_HISTORY_SIZE;

    for (int i = 0; i < q_table_visits; i++)
        avg = avg + q_table_idx[i];

    return avg / q_table_visits;
}

int get_next_lg_state(int q_table[Q_TABLE_SIZE][Q_TABLE_HISTORY_SIZE], int q_table_visits[Q_TABLE_SIZE])
{
    int epsilon = rand() % 100;
    int zero_cnt = 0;

    for (int i = 0; i < Q_TABLE_SIZE; i++)
    {
        if (q_table_visits[i] == 0)
            return i;
    }

    if (epsilon > 5)
    {
        int max_index = 0;
        int max_val = -100000;

        for (int i = 0; i < Q_TABLE_SIZE; i++)
        {
#ifdef Q_TABLE_AVG_EN
            int avg = q_table_idx_avg(q_table[i], q_table_visits[i]);

            if (avg >= max_val)
            {
                max_val     = avg;
                max_index   = i;
            }

#else
            int history_cnt = q_table_visits[i];

            if (history_cnt > Q_TABLE_HISTORY_SIZE)
                history_cnt = Q_TABLE_HISTORY_SIZE;

            for (int j = 0; j < history_cnt; j++)
            {
                if (q_table[i][j] >= max_val)
                {
                    max_val     = q_table[i][j];
                    max_index   = i;
                }
            }
#endif
        }

        return max_index;
    }

    return rand() % Q_TABLE_SIZE;
}

void set_state_constants(float state_constants[Q_STATE_SIZE], int state_index)
{
    int val_divisor = 1;

    for (int i = 0; i < Q_STATE_SIZE; i++)
    {
        int val = (state_index / val_divisor) % Q_TABLE_STEPS;

        state_constants[i] = (((float)val)/((float)(Q_TABLE_STEPS - 1)) - 0.5f) * 2.0f;

        val_divisor = val_divisor * Q_TABLE_STEPS;
    }
}

DDPG* create_ddpg_test()
{
    int layers[LAYER_SIZE] = {64, 32};

    return ddpg_create(STATE_SIZE,
                       ACTION_SIZE,
                       NULL,
                       LAYER_SIZE,
                       layers,
                       LAYER_SIZE,
                       layers,
                       MEMORY_SIZE,
                       BATCH_SIZE,
                       REWARD_SIZE);
}

int g_q_table[Q_TABLE_SIZE][Q_TABLE_HISTORY_SIZE] = {0};
int g_q_table_offset[Q_TABLE_SIZE] = {0};
int g_q_table_visits[Q_TABLE_SIZE] = {0};

uint64_t g_episode = 0;

pthread_mutex_t g_q_table_lock;

#define TRAINING_THREAD_CNT 8

volatile int g_th_running[TRAINING_THREAD_CNT] = {0};

void increment_q_table_visits(int state_index)
{
    pthread_mutex_lock(&g_q_table_lock);
    g_q_table_visits[state_index]++;
    pthread_mutex_unlock(&g_q_table_lock);
}

void* lgrl_train_thread(void* arg)
{
    float       state[STATE_SIZE]   = {0};
    float       reward[REWARD_SIZE] = {0};
    float*      action              = NULL;
    uint64_t    power               = 0;
    uint64_t    step                = 0;
    uint64_t    measured_energy     = 0;
    float       avg_reward          = 0.0f;
    float       avg_core_cnt        = 0.0f;
    float       avg_frequency_cnt   = 0.0f;

    float       state_constants[Q_STATE_SIZE]     = {0};

    int state_index = get_next_lg_state(g_q_table, g_q_table_visits);

    increment_q_table_visits(state_index);

    test_env env = {0};

    environment_init(&env);

    set_state_constants(state_constants, state_index);

    power = environment_step(&env);

    lgrl_state(&env, state, power);

    DDPG* ddpg = create_ddpg_test();

    ddpg_new_episode(ddpg);

    while (step < MEASURE_INTERVAL)
    {
        action = ddpg_action(ddpg, state);

        process_action(&env, action);

        lgrl_reward(reward, state, action, state_constants);

        power = environment_step(&env);

        lgrl_state(&env, state, power);

        if (step % MEASURE_INTERVAL == 0)
            ddpg_observe(ddpg, action, reward, state, 1);
        else
            ddpg_observe(ddpg, action, reward, state, 0);

        ddpg_train(ddpg, 0.99);

        ddpg_soft_update_target_networks(ddpg, .005);

        if ((step % MEASURE_INTERVAL) >= (MEASURE_INTERVAL - RESULT_MEASURE_INTERVAL))
        {
            avg_reward = avg_reward + reward[0];
            avg_core_cnt = avg_core_cnt + (float)environemnt_get_online_cores(&env);
            avg_frequency_cnt = avg_frequency_cnt + (float)environemnt_get_frequency(&env);
            measured_energy = measured_energy + power;
        }

        step++;
    }

    ddpg_destroy(ddpg);

    avg_reward          = avg_reward / (float)RESULT_MEASURE_INTERVAL;
    avg_core_cnt        = avg_core_cnt / (float)RESULT_MEASURE_INTERVAL;
    avg_frequency_cnt   = avg_frequency_cnt / (float)RESULT_MEASURE_INTERVAL;

    uint64_t lg_power_loss = measured_energy;

    pthread_mutex_lock(&g_q_table_lock);

    printf("%4lu: E=%9lu , F=%6.3f , C=%6.3f, R=%+.3f, ",
           g_episode++,
           lg_power_loss,
           avg_frequency_cnt,
           avg_core_cnt,
           avg_reward);

    print_float_vector(state_constants, Q_STATE_SIZE);

    int lg_reward = -(lg_power_loss / RESULT_MEASURE_INTERVAL);

    printf(", R=%+5d", lg_reward);

    g_q_table[state_index][g_q_table_offset[state_index]++] = lg_reward;

    if (g_q_table_offset[state_index] >= Q_TABLE_HISTORY_SIZE)
        g_q_table_offset[state_index] = 0;

#ifdef Q_TABLE_AVG_EN
    int q_state_avg = q_table_idx_avg(g_q_table[state_index], g_q_table_visits[state_index]);

    printf(", avg: %+5d", q_state_avg);
#endif

    printf(", state: %4d, v: %3d, Q(", state_index, g_q_table_visits[state_index]);
    print_int_vector(g_q_table[state_index], Q_TABLE_HISTORY_SIZE);
    printf(")");

    printf("\n");

    pthread_mutex_unlock(&g_q_table_lock);

    int th_id = *(int*)arg;
    g_th_running[th_id] = 0;

    return NULL;
}

void lgrl_train()
{
    pthread_t th[TRAINING_THREAD_CNT];

    int th_id[TRAINING_THREAD_CNT] = {0};

    // Start threads
    for (int i = 0; i < TRAINING_THREAD_CNT; i++)
    {
        g_th_running[i] = 1;
        th_id[i] = i;
        pthread_create(&th[i], NULL, lgrl_train_thread, (void*)&th_id[i]);
    }

    while (1)
    {
        for (int i = 0; i < TRAINING_THREAD_CNT; i++)
        {
            if (g_th_running[i] == 0)
            {
                g_th_running[i] = 1;
                pthread_join(th[i], NULL);
                pthread_create(&th[i], NULL, lgrl_train_thread, (void*)&th_id[i]);
            }
        }
    }
}

/*
void lgrl_train()
{
    float       state[STATE_SIZE]   = {0};
    float       reward[REWARD_SIZE] = {0};
    float*      action              = NULL;
    uint64_t    power               = 0;
    uint64_t    step                = 0;
    uint64_t    episode              = 0;
    uint64_t    prev_energy         = 0;
    uint64_t    measured_energy     = 0;
    float       avg_reward          = 0.0f;
    float       avg_core_cnt        = 0.0f;
    float       avg_frequency_cnt   = 0.0f;

    float       state_constants[Q_STATE_SIZE]     = {0};

    int q_table[Q_TABLE_SIZE][Q_TABLE_HISTORY_SIZE] = {0};
    int q_table_offset[Q_TABLE_SIZE] = {0};
    int q_table_visits[Q_TABLE_SIZE] = {0};
    int state_index = 0;

    test_env env = {0};

    environment_init(&env);

    set_state_constants(state_constants, state_index);

    power = environment_step(&env);

    lgrl_state(&env, state, power);

    DDPG* ddpg = create_ddpg_test();

    ddpg_new_episode(ddpg);

    while (1)
    {
        action = ddpg_action(ddpg, state);

        process_action(&env, action);

        lgrl_reward(reward, state, action, state_constants);

        power = environment_step(&env);

        lgrl_state(&env, state, power);

        if (step % MEASURE_INTERVAL == 0)
            ddpg_observe(ddpg, action, reward, state, 1);
        else
            ddpg_observe(ddpg, action, reward, state, 0);

        ddpg_train(ddpg, 0.99);

        ddpg_soft_update_target_networks(ddpg, .005);

        if ((step % MEASURE_INTERVAL) >= (MEASURE_INTERVAL - RESULT_MEASURE_INTERVAL))
        {
            avg_reward = avg_reward + reward[0];
            avg_core_cnt = avg_core_cnt + (float)environemnt_get_online_cores(&env);
            avg_frequency_cnt = avg_frequency_cnt + (float)environemnt_get_frequency(&env);
            measured_energy = measured_energy + power;
        }

        if (step % MEASURE_INTERVAL == 0)
        {
            avg_reward          = avg_reward / (float)RESULT_MEASURE_INTERVAL;
            avg_core_cnt        = avg_core_cnt / (float)RESULT_MEASURE_INTERVAL;
            avg_frequency_cnt   = avg_frequency_cnt / (float)RESULT_MEASURE_INTERVAL;

            uint64_t lg_power_loss = measured_energy - prev_energy;

            printf("%4lu: %4lu: E=%9lu , F=%6.3f , C=%6.3f, R=%+.3f, ",
                   episode,
                   step/1000,
                   lg_power_loss,
                   avg_frequency_cnt,
                   avg_core_cnt,
                   avg_reward);

            print_float_vector(state_constants, Q_STATE_SIZE);

            int lg_reward = -(lg_power_loss / RESULT_MEASURE_INTERVAL);

            printf(", R=%+5d", lg_reward);

            q_table[state_index][q_table_offset[state_index]++] = lg_reward;

            if (q_table_offset[state_index] >= Q_TABLE_HISTORY_SIZE)
                q_table_offset[state_index] = 0;

#ifdef Q_TABLE_AVG_EN
            int q_state_avg = q_table_idx_avg(q_table[state_index], q_table_visits[state_index]);

            printf(", avg: %+5d", q_state_avg);
#endif

            printf(", state: %4d, v: %3d, Q(", state_index, q_table_visits[state_index]);
            print_int_vector(q_table[state_index], Q_TABLE_HISTORY_SIZE);
            printf(")");

            state_index = get_next_lg_state(q_table, q_table_visits);

            q_table_visits[state_index]++;

            set_state_constants(state_constants, state_index);

            printf("\n");

            environment_init(&env);
            environment_random_set(&env);
            power = environment_step(&env);
            lgrl_state(&env, state, power);

            measured_energy     = 0;
            prev_energy         = environment_get_total_energy(&env);
            avg_reward          = 0.0f;
            avg_core_cnt        = 0.0f;
            avg_frequency_cnt   = 0.0f;

            episode++;

            ddpg_destroy(ddpg);

            ddpg = create_ddpg_test();

            ddpg_new_episode(ddpg);
        }

        step++;
    }
}
*/

void main()
{
    DIVIDER("START");

    ddpg_init();

    pthread_mutex_init(&g_q_table_lock, NULL);

    lgrl_train();
    //environment_dump_power_matrix();

    pthread_mutex_destroy(&g_q_table_lock);

    DIVIDER("END");
}
