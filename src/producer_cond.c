/*
 producer_cond.c
 Producer/Consumer з mutex + condition variables (monitor-like).
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

typedef struct {
    int *buf;
    int capacity;
    int in;
    int out;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
} buffer_t;

void buffer_init(buffer_t *b, int capacity) {
    b->buf = malloc(sizeof(int)*capacity);
    b->capacity = capacity;
    b->in = 0;
    b->out = 0;
    b->count = 0;
    pthread_mutex_init(&b->mutex, NULL);
    pthread_cond_init(&b->not_empty, NULL);
    pthread_cond_init(&b->not_full, NULL);
}

void buffer_destroy(buffer_t *b) {
    free(b->buf);
    pthread_mutex_destroy(&b->mutex);
    pthread_cond_destroy(&b->not_empty);
    pthread_cond_destroy(&b->not_full);
}

volatile int running = 1;

void* producer(void *arg) {
    buffer_t *b = (buffer_t*)arg;
    unsigned int seed = time(NULL) ^ pthread_self();
    while (1) {
        int val = rand_r(&seed) % 1000;
        pthread_mutex_lock(&b->mutex);
        while (b->count == b->capacity) {
            pthread_cond_wait(&b->not_full, &b->mutex); // очікуємо, поки з'явиться місце
        }
        // вставка
        b->buf[b->in] = val;
        printf("[Producer %lu] записав %d на %d\n", (unsigned long)pthread_self(), val, b->in);
        b->in = (b->in + 1) % b->capacity;
        b->count++;
        pthread_cond_signal(&b->not_empty);
        pthread_mutex_unlock(&b->mutex);
        usleep(100000 + (rand_r(&seed) % 100000));
    }
    return NULL;
}

void* consumer(void *arg) {
    buffer_t *b = (buffer_t*)arg;
    while (1) {
        pthread_mutex_lock(&b->mutex);
        while (b->count == 0) {
            pthread_cond_wait(&b->not_empty, &b->mutex); // чекаємо появи даних
        }
        int val = b->buf[b->out];
        printf("  [Consumer %lu] взяв %d з %d\n", (unsigned long)pthread_self(), val, b->out);
        b->out = (b->out + 1) % b->capacity;
        b->count--;
        pthread_cond_signal(&b->not_full);
        pthread_mutex_unlock(&b->mutex);
        usleep(150000);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 5) {
        printf("Використання: %s <buf_size> <producers> <consumers> <runtime_sec>\n", argv[0]);
        return 1;
    }
    int buf_size = atoi(argv[1]);
    int producers = atoi(argv[2]);
    int consumers = atoi(argv[3]);
    int runtime = atoi(argv[4]);

    buffer_t buf;
    buffer_init(&buf, buf_size);

    pthread_t *prod_t = malloc(sizeof(pthread_t)*producers);
    pthread_t *cons_t = malloc(sizeof(pthread_t)*consumers);

    for (int i = 0; i < producers; ++i) pthread_create(&prod_t[i], NULL, producer, &buf);
    for (int i = 0; i < consumers; ++i) pthread_create(&cons_t[i], NULL, consumer, &buf);

    sleep(runtime);

    // відміна потоків
    for (int i = 0; i < producers; ++i) pthread_cancel(prod_t[i]);
    for (int i = 0; i < consumers; ++i) pthread_cancel(cons_t[i]);

    // пробудити очікуючі потоки, щоб вони могли вийти
    pthread_mutex_lock(&buf.mutex);
    pthread_cond_broadcast(&buf.not_empty);
    pthread_cond_broadcast(&buf.not_full);
    pthread_mutex_unlock(&buf.mutex);

    for (int i = 0; i < producers; ++i) pthread_join(prod_t[i], NULL);
    for (int i = 0; i < consumers; ++i) pthread_join(cons_t[i], NULL);

    free(prod_t);
    free(cons_t);

    buffer_destroy(&buf);
    printf("Головний: завершення програми (умовні змінні)\n");
    return 0;
}
