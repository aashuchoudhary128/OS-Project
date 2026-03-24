#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define BUFFER_SIZE 10
#define NUM_ITEMS 10

int buffer[BUFFER_SIZE];
int front = 0, rear = 0, count = 0;

int next_item = 0; 

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

#define MAX_MATRIX_SIZE 500
int A[MAX_MATRIX_SIZE][MAX_MATRIX_SIZE], B[MAX_MATRIX_SIZE][MAX_MATRIX_SIZE], C[MAX_MATRIX_SIZE][MAX_MATRIX_SIZE];
int N;  

void* producer(void* arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        if (next_item >= NUM_ITEMS) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }
        int item = next_item++;  
        buffer[rear] = item;
        rear = (rear + 1) % BUFFER_SIZE;
        count++;
        printf("Produced: %d\n", item);
        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);
        usleep(100000);
    }
    pthread_exit(NULL);
}

void* consumer(void* arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        if (next_item >= NUM_ITEMS && count == 0) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        while (count == 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }
        int item = buffer[front];
        front = (front + 1) % BUFFER_SIZE;
        count--;
        printf("Consumed: %d\n", item);
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);
        usleep(150000);
    }
    pthread_exit(NULL);
}

typedef struct {
    int start_row;
    int end_row;
} thread_data;

void* multiply(void* arg) {
    thread_data* data = (thread_data*)arg;
    for (int i = data->start_row; i < data->end_row; i++) {
        for (int j = 0; j < N; j++) {
            C[i][j] = 0;
            for (int k = 0; k < N; k++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
    pthread_exit(NULL);
}

void initialize_matrices() {
    srand(time(NULL)); 
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            A[i][j] = rand() % 10;
            B[i][j] = rand() % 10;
        }
    }
}

int main() {
    int choice, thread_count;
    printf("Select an application:\n");
    printf("1. Producer-Consumer\n");
    printf("2. Matrix Multiplication\n");
    printf("Enter choice (1 or 2): ");
    scanf("%d", &choice);
    printf("Enter number of threads: ");
    scanf("%d", &thread_count);

    if (choice == 1) {
        pthread_t producers[thread_count], consumers[thread_count];

        clock_t start_time = clock();

        for (int i = 0; i < thread_count; i++)
            pthread_create(&producers[i], NULL, producer, NULL);
        for (int i = 0; i < thread_count; i++)
            pthread_create(&consumers[i], NULL, consumer, NULL);

        for (int i = 0; i < thread_count; i++)
            pthread_join(producers[i], NULL);
        for (int i = 0; i < thread_count; i++)
            pthread_join(consumers[i], NULL);

        clock_t end_time = clock();
        double time_spent = (double)(end_time - start_time) / CLOCKS_PER_SEC;

        printf("Producer-Consumer execution time: %.3f seconds\n", time_spent);

    } else if (choice == 2) {
        printf("Enter matrix size N (max %d): ", MAX_MATRIX_SIZE);
        scanf("%d", &N);
        if (N > MAX_MATRIX_SIZE) {
            printf("Size exceeds maximum allowed (%d). Setting to max.\n", MAX_MATRIX_SIZE);
            N = MAX_MATRIX_SIZE;
        }

        initialize_matrices();

        pthread_t threads[thread_count];
        thread_data data[thread_count];

        int rows_per_thread = N / thread_count;
        if (rows_per_thread == 0) rows_per_thread = 1;

        clock_t start_time = clock();

        for (int i = 0; i < thread_count; i++) {
            data[i].start_row = i * rows_per_thread;
            data[i].end_row = (i == thread_count - 1) ? N : (i + 1) * rows_per_thread;

            pthread_create(&threads[i], NULL, multiply, &data[i]);
        }

        for (int i = 0; i < thread_count; i++)
            pthread_join(threads[i], NULL);

        clock_t end_time = clock();
        double time_spent = (double)(end_time - start_time) / CLOCKS_PER_SEC;

        printf("Matrix multiplication with %d threads took %.3f seconds.\n",
               thread_count, time_spent);
    } else {
        printf("Invalid choice.\n");
    }
    return 0;
}