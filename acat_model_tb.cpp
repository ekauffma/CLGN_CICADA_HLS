#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "acat_model.h"
#include "types.h"

// Function to read input from a file
in_t *read_input_from_file(const char *filename, size_t n_events) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Could not open %s for reading.\n", filename);
        return NULL;
    }

    size_t capacity = n_events * 18 * 14;
    in_t *input = (in_t *)malloc(capacity * sizeof(in_t));
    if (!input) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        fclose(file);
        return NULL;
    }
    
    size_t line = 0;
    size_t index = 0;
    int val;
    size_t vals_in_line = 0;

    while (fscanf(file, "%d", &val) == 1) {
        if (val < 0 || val > 256) {
            fprintf(stderr, "Invalid value: %d at index %zu\n", val, index);
            free(input);
            fclose(file);
            return NULL;
        }

        input[index++] = (in_t)val;
        vals_in_line++;

        if (vals_in_line == 18 * 14) {
            vals_in_line = 0;
            line++;

            if (line >= n_events) break;
        }
    }

    if (line < n_events) {
        printf("Warning: requested %zu lines, but only %zu available in file.\n", n_events, line);
    }

    fclose(file);
    return input;

}

// Function to read exactly n_events lines from reference file
out_t *read_expected_output_from_file(const char *filename, size_t n_events) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return NULL;
    }

    out_t *output = (out_t *)malloc(n_events * sizeof(out_t));
    if (!output) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(file);
        return NULL;
    }

    size_t index = 0;
    double temp;
    while (index < n_events && fscanf(file, "%lf", &temp) == 1) {
        output[index] = (out_t)temp;
        index++;
    }

    if (index < n_events) {
        fprintf(stderr, "Warning: Expected %zu values, but only read %zu from file.\n", n_events, index);
    }

    fclose(file);

    return output;
}


void apply_logic_net(in_t const *inp, out_t *out, size_t len) {
    in_t *inp_temp = (in_t *)malloc(252*sizeof(in_t));
    out_t out_temp;

    // run inference one event at a time
    for (size_t i = 0; i < len; ++i) {
        for (size_t j = 0; j < 252; ++j) {
            inp_temp[j] = inp[i * 252 + j];
        }
        apply_logic_net_one_event(inp_temp, out_temp);
        out[i] = out_temp;
    }
    free(inp_temp);
}


int main() {
    size_t n_events = 30;
    printf("n_events = %ld\n", n_events);

    in_t *test_input = read_input_from_file("x_val.txt", n_events);

    // printf("input example = \n");
    // for (size_t n = 0; n < 14*18; ++n) { 
    //     printf("%d ", (int)test_input[n]);
    //     if ((n + 1) % 16 == 0) printf("\n");
    // }
    // printf("\n");

    out_t *test_output = (out_t *)malloc(n_events * sizeof(out_t));

    apply_logic_net(test_input, test_output, n_events);

    printf("test_output = \n");
    for (size_t j = 0; j < n_events; ++j) { 
        printf("%f ", (float)test_output[j]);
        if ((j + 1) % 16 == 0) printf("\n");
    }
    printf("\n");

    out_t *expected_output = read_expected_output_from_file("y_val_ref.txt", n_events);
    printf("expected_output = \n");
    for (size_t k = 0; k < n_events; ++k) { 
        printf("%f ", (float)expected_output[k]);
        if ((k + 1) % 16 == 0) printf("\n");
    }
    printf("\n");

    int match = 0;
    for (size_t l = 0; l < n_events; ++l) {
        if (test_output[l] != expected_output[l]) {
            fprintf(stderr, "Mismatch at index %zu: expected %f, got %f\n", l, (float)expected_output[l], (float)test_output[l]);
            match = 1;
        }
    }

    printf(match ? "Test failed!\n" : "Test passed!\n");

    free(test_input);
    free(test_output);
    free(expected_output);

    printf("Match = %d\n", match);
    return match;
}
