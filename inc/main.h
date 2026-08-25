#ifndef __MAIN_H__
#define __MAIN_H__

#include "stdint.h"


#define STATE_SIZE      2
#define ACTION_SIZE     1
#define REWARD_SIZE     1
#define MEMORY_SIZE     5000
#define BATCH_SIZE      64

#define LAYER_SIZE      2

#define MEASURE_INTERVAL 5000

#define Q_STATE_SIZE    6
#define Q_TABLE_STEPS   10
#define Q_TABLE_SIZE (Q_TABLE_STEPS*Q_TABLE_STEPS*Q_TABLE_STEPS*Q_TABLE_STEPS*Q_TABLE_STEPS*Q_TABLE_STEPS)

#define Q_TABLE_HISTORY_EN
#define Q_TABLE_HISTORY_SIZE    6

#define Q_TABLE_AVG_EN

typedef struct test_env
{
    uint64_t    total_energy;
    uint64_t    frequency;
    uint64_t    online_cores;
    int         frequency_idx;
} test_env;

void environment_init(test_env* env);
void environment_random_set(test_env* env);

uint64_t environment_step(test_env* env);

void environment_scale_frequency(test_env* env, int scale);

uint64_t environment_get_total_energy(test_env* env);
uint64_t environemnt_get_online_cores(test_env* env);
uint64_t environemnt_get_frequency(test_env* env);
uint64_t environment_get_max_power();
uint64_t environment_get_max_frequency();
uint64_t environment_get_max_cores();

void environment_dump_power_matrix();


typedef struct dt_node {
    int is_leaf;          // True if this is a final prediction node
    int feature_index;    // Which feature to test (e.g., 0 for Weight, 1 for Color)
    float threshold;      // The value to compare the feature against
    int predicted_class;  // The prediction (only used if is_leaf == true)
    
    struct dt_node* left;    // Branch if feature < threshold
    struct dt_node* right;   // Branch if feature >= threshold
} dt_node;

dt_node* create_dt_node(int is_leaf, int feature_index, float threshold, int predicted_class);
int dt_predict(dt_node* root, float* features);
void free_dt_tree(dt_node* root);

#endif
