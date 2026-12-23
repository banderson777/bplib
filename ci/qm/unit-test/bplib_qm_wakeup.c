/* SPDX-License-Identifier: Apache-2.0
 * Linux host test. Synchronize at the actual worker wait instead of
 * assuming the worker has gone to sleep after a fixed delay. */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include "osapi.h"
#include "bplib_inst.h"
#include "bplib_qm.h"

static BPLib_Instance_t inst;
static sem_t sleeping;
static BPLib_Bundle_t normal, signal_bundle;
static BPLib_Bundle_t *handled;

/** Provide the real-time clock used for default pthread condition deadlines. */
int32 OS_GetLocalTime(OS_time_t *time)
{
    struct timespec now;
    assert(clock_gettime(CLOCK_REALTIME, &now) == 0);
    *time = OS_TimeFromTotalMilliseconds((int64)now.tv_sec * 1000 + now.tv_nsec / 1000000);
    return OS_SUCCESS;
}

int __real_pthread_cond_timedwait(pthread_cond_t *, pthread_mutex_t *, const struct timespec *);
int __wrap_pthread_cond_timedwait(pthread_cond_t *, pthread_mutex_t *, const struct timespec *);

/** Announce a real wait under the same mutex used by the producer. */
int __wrap_pthread_cond_timedwait(pthread_cond_t *cv, pthread_mutex_t *lock, const struct timespec *until)
{
    if (cv == &inst.GenericWorkerJobs[BPLIB_QM_PRIORITY_NORMAL].cv_pull)
    {
        assert(sem_post(&sleeping) == 0);
    }
    return __real_pthread_cond_timedwait(cv, lock, until);
}

/** Record which item the real dispatcher selected without running BP processing. */
static BPLib_QM_JobState_t record(BPLib_Instance_t *instance, BPLib_Bundle_t *bundle)
{
    assert(instance == &inst);
    handled = bundle;
    return BUNDLE_FREED;
}

BPLib_QM_JobFunc_t BPLib_QM_JobLookup(BPLib_QM_JobState_t state)
{
    assert(state == CONTACT_IN_BI_TO_EBP);
    return record;
}

static void *worker(void *arg)
{
    (void)arg;
    assert(BPLib_QM_WorkerRunJob(&inst, 0, 3000) == BPLIB_SUCCESS);
    return NULL;
}

static void submit(BPLib_Bundle_t *bundle, BPLib_QM_Priority_t priority)
{
    assert(BPLib_QM_CreateJob(&inst, bundle, CONTACT_IN_BI_TO_EBP, priority, 0) == BPLIB_SUCCESS);
}

/* Two producers use different queues. Each of two workers consumes half
 * the stream. Small queues force concurrent pushes and space notifications. */
enum { PER_QUEUE = 512 };
static BPLib_QM_WaitQueue_t normal_q, admin_q;
static int received[2][PER_QUEUE];

static void *produce(void *arg)
{
    bool admin = arg == &admin_q;
    for (int i = 0; i < PER_QUEUE; ++i)
    {
        int value = i + (admin ? PER_QUEUE : 0);
        bool ok = admin ? BPLib_QM_PushAdminJob(&normal_q, &admin_q, &value, 3000)
                        : BPLib_QM_WaitQueueTryPush(&normal_q, &value, 3000);
        assert(ok);
    }
    return NULL;
}

static void *consume(void *arg)
{
    int *out = arg;
    for (int i = 0; i < PER_QUEUE; ++i)
    {
        assert(BPLib_QM_PullNextJob(&normal_q, &admin_q, &out[i], 3000));
    }
    return NULL;
}

static void concurrent_jobs(void)
{
    pthread_t threads[4];
    bool seen[2 * PER_QUEUE] = {false};
    assert(BPLib_QM_WaitQueueInit(&normal_q, sizeof(int), 4));
    assert(BPLib_QM_WaitQueueInit(&admin_q, sizeof(int), 4));
    assert(pthread_create(&threads[0], NULL, consume, received[0]) == 0);
    assert(pthread_create(&threads[1], NULL, consume, received[1]) == 0);
    assert(pthread_create(&threads[2], NULL, produce, &normal_q) == 0);
    assert(pthread_create(&threads[3], NULL, produce, &admin_q) == 0);
    for (int i = 0; i < 4; ++i) assert(pthread_join(threads[i], NULL) == 0);
    for (int i = 0; i < 2; ++i)
    {
        for (int j = 0; j < PER_QUEUE; ++j)
        {
            int value = received[i][j];
            assert(value >= 0 && value < 2 * PER_QUEUE && !seen[value]);
            seen[value] = true;
        }
    }
    assert(BPLib_QM_WaitQueueIsEmpty(&normal_q) && BPLib_QM_WaitQueueIsEmpty(&admin_q));
    BPLib_QM_WaitQueueDestroy(&normal_q);
    BPLib_QM_WaitQueueDestroy(&admin_q);
}

int main(void)
{
    pthread_t thread;
    BPLib_QM_WaitQueue_t *jobs = inst.GenericWorkerJobs;
    assert(sem_init(&sleeping, 0, 0) == 0);
    for (int i = 0; i < BPLIB_QM_NUM_PRIORITIES; ++i)
    {
        assert(BPLib_QM_WaitQueueInit(&jobs[i], sizeof(BPLib_QM_Job_t), 2));
    }
    inst.NumWorkers = 1;
    inst.RegisteredWorkers[0].CurrJob.NextState = NO_NEXT_STATE;

    /* No normal job may be needed to wake the administrative path. */
    assert(pthread_create(&thread, NULL, worker, NULL) == 0);
    assert(sem_wait(&sleeping) == 0);
    submit(&signal_bundle, BPLIB_QM_PRIORITY_ADMIN_REC);
    assert(pthread_join(thread, NULL) == 0);
    assert(handled == &signal_bundle);

    /* Preserve priority, bounded capacity and normal progress. */
    submit(&normal, BPLIB_QM_PRIORITY_NORMAL);
    submit(&signal_bundle, BPLIB_QM_PRIORITY_ADMIN_REC);
    submit(&signal_bundle, BPLIB_QM_PRIORITY_ADMIN_REC);
    assert(BPLib_QM_CreateJob(&inst, &signal_bundle, CONTACT_IN_BI_TO_EBP,
                              BPLIB_QM_PRIORITY_ADMIN_REC, 0) == BPLIB_QM_PUSH_ERROR);
    for (int i = 0; i < 3; ++i)
    {
        handled = NULL;
        assert(BPLib_QM_WorkerRunJob(&inst, 0, 0) == BPLIB_SUCCESS);
        assert(handled == (i == 2 ? &normal : &signal_bundle));
    }
    assert(BPLib_QM_IsIngressIdle(&inst));
    submit(&signal_bundle, BPLIB_QM_PRIORITY_ADMIN_REC);
    assert(!BPLib_QM_IsIngressIdle(&inst));
    assert(BPLib_QM_WorkerRunJob(&inst, 0, 0) == BPLIB_SUCCESS);
    assert(BPLib_QM_WorkerRunJob(&inst, 0, 0) == BPLIB_TIMEOUT);
    assert(BPLib_QM_WorkerRunJob(&inst, 0, 5) == BPLIB_TIMEOUT);

    for (int i = 0; i < BPLIB_QM_NUM_PRIORITIES; ++i)
    {
        BPLib_QM_WaitQueueDestroy(&jobs[i]);
    }
    concurrent_jobs();
    assert(sem_destroy(&sleeping) == 0);
    return 0;
}
