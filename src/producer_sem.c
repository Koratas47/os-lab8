#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

typedef struct {
    int *buf;
    int capacity;
    int in;
    int out;
    sem_t empty; // кількість вільних слотів
    sem_t full;  // кількість заповнених слотів
    pthread_mutex_t mutex;
} circ_buffer_t;

volatile int running = 1;

void buffer_init(circ_buffer_t *b, int capacity) {
    b->buf = malloc(sizeof(int)*capacity);
    b->capacity = capacity;
    b->in = 0;
    b->out = 0;
    sem_init(&b->empty, 0, capacity);
    sem_init(&b->full, 0, 0);
    pthread_mutex_init(&b->mutex, NULL);
}

void buffer_destroy(circ_buffer_t *b) {
    free(b->buf);
    sem_destroy(&b->empty);
    sem_destroy(&b->full);
    pthread_mutex_destroy(&b->mutex);
}

/* Виробник */
void* producer(void *arg) {
    circ_buffer_t *b = (circ_buffer_t*)arg;
    unsigned int seed = time(NULL) ^ pthread_self();
    while (1) {
        // генеруєм число
        int val = rand_r(&seed) % 1000;

        // почекати на доступний слот (sem_wait - точка скасування)
        if (sem_wait(&b->empty) == -1) break;

        // захистити доступ до буферу
        pthread_mutex_lock(&b->mutex);
        b->buf[b->in] = val;
        printf("[Producer %lu] записав %d на позицію %d\n", (unsigned long)pthread_self(), val, b->in);
        b->in = (b->in + 1) % b->capacity;
        pthread_mutex_unlock(&b->mutex);

        // сигналізувати, що з'явився заповнений слот
        sem_post(&b->full);

        // трохи поспати, щоб симулювати час виробництва
        usleep(100000 + (rand_r(&seed) % 100000));
    }
    // вихід
    return NULL;
}

/* Споживач */
void* consumer(void *arg) {
    circ_buffer_t *b = (circ_buffer_t*)arg;
    while (1) {
        // чекати заповнений слот
        if (sem_wait(&b->full) == -1) break;

        pthread_mutex_lock(&b->mutex);
        int val = b->buf[b->out];
        printf("  [Consumer %lu] взяв %d з позиції %d\n", (unsigned long)pthread_self(), val, b->out);
        b->out = (b->out + 1) % b->capacity;
        pthread_mutex_unlock(&b->mutex);

        // звільнити слот
        sem_post(&b->empty);

        // обробка спожитого елементу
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

    circ_buffer_t buf;
    buffer_init(&buf, buf_size);

    pthread_t *prod_t = malloc(sizeof(pthread_t)*producers);
    pthread_t *cons_t = malloc(sizeof(pthread_t)*consumers);

    // створюємо потоки виробників
    for (int i = 0; i < producers; ++i) {
        pthread_create(&prod_t[i], NULL, producer, &buf);
    }
    // створюємо потоки споживачів
    for (int i = 0; i < consumers; ++i) {
        pthread_create(&cons_t[i], NULL, consumer, &buf);
    }

    // даємо попрацювати певний час
    sleep(runtime);

    // відміна всіх потоків (sem_wait є точкою скасування)
    for (int i = 0; i < producers; ++i) pthread_cancel(prod_t[i]);
    for (int i = 0; i < consumers; ++i) pthread_cancel(cons_t[i]);

    // розблокувати можливі sem_wait: постимо багато разів
    for (int i = 0; i < producers + consumers + buf_size; ++i) {
        sem_post(&buf.full);
        sem_post(&buf.empty);
    }

    for (int i = 0; i < producers; ++i) pthread_join(prod_t[i], NULL);
    for (int i = 0; i < consumers; ++i) pthread_join(cons_t[i], NULL);

    free(prod_t);
    free(cons_t);

    buffer_destroy(&buf);
    printf("Головний: завершення програми (семафори)\n");
    return 0;
}
