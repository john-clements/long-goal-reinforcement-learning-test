#include "stdio.h"
#include "stdint.h"
#include "stdlib.h"
#include "string.h"
#include "time.h"

#include "main.h"

dt_node* create_dt_node(int is_leaf, int feature_index, float threshold, int predicted_class)
{
    dt_node* node = (dt_node*)malloc(sizeof(dt_node));
    node->is_leaf = is_leaf;
    node->feature_index = feature_index;
    node->threshold = threshold;
    node->predicted_class = predicted_class;
    node->left = NULL;
    node->right = NULL;

    return node;
}

int dt_predict(dt_node* root, float* features)
{
    // If we reach a leaf, return the classification
    if (root->is_leaf)
        return root->predicted_class;
    
    // Otherwise, check the threshold and branch left or right
    if (features[root->feature_index] < root->threshold)
        return dt_predict(root->left, features);
    else
        return dt_predict(root->right, features);
}

void free_dt_tree(dt_node* root)
{
    if (root == NULL)
        return;

    free_dt_tree(root->left);
    free_dt_tree(root->right);

    free(root);
}