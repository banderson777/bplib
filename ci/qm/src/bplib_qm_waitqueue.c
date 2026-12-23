/*
 * NASA Docket No. GSC-19,559-1, and identified as "Delay/Disruption Tolerant Networking 
 * (DTN) Bundle Protocol (BP) v7 Core Flight System (cFS) Application Build 7.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may not use this 
 * file except in compliance with the License. You may obtain a copy of the License at 
 *
 * http://www.apache.org/licenses/LICENSE-2.0 
 *
 * Unless required by applicable law or agreed to in writing, software distributed under 
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF 
 * ANY KIND, either express or implied. See the License for the specific language 
 * governing permissions and limitations under the License. The copyright notice to be 
 * included in the software is as follows: 
 *
 * Copyright 2025 United States Government as represented by the Administrator of the 
 * National Aeronautics and Space Administration. All Rights Reserved.
 *
 */

#include "bplib_lab_trace.h"
#include "bplib_qm_waitqueue.h"
#ifdef BPLIB_LUNAR_TRACE
#include "bplib_bblocks.h"
#include <stdatomic.h>
static atomic_uintptr_t traced_queue;

void BPLib_QM_TraceEgressQueue(BPLib_QM_WaitQueue_t *queue)
{
    atomic_store(&traced_queue, (uintptr_t)queue);
}

/** Read the primary identity while the queue mutex protects bundle ownership. */
static void trace_item(const char *stage, const void *item, size_t depth, uint64_t ready)
{
    BPLib_Bundle_t *bundle;
    memcpy(&bundle, item, sizeof(bundle));
    BPLAB(stage, "id=%u src=%llu created=%llu seq=%llu admin=%u depth=%zu ready=%llu thread=%lu",
          (unsigned)bundle->blocks.PrimaryBlock.BundleId,
          (unsigned long long)bundle->blocks.PrimaryBlock.SrcEID.Node,
          (unsigned long long)bundle->blocks.PrimaryBlock.Timestamp.CreateTime,
          (unsigned long long)bundle->blocks.PrimaryBlock.Timestamp.SequenceNumber,
          (unsigned)((bundle->blocks.PrimaryBlock.BundleProcFlags & BPLIB_BUNDLE_PROC_ADMIN_RECORD_FLAG) != 0),
          depth, (unsigned long long)ready, (unsigned long)pthread_self());
}
#endif

#include <string.h>
#include <stdlib.h>
#include <time.h>

#include <errno.h>
#include <stdio.h>
#include "osapi.h"

static void ms_to_abstimeout(uint32_t ms, struct timespec *ts)
{
    int64_t AbsTimeoutInMsec;
    OS_time_t time;

    if (ts == NULL)
    {
        return;
    }

    /* This is super cleugy but it gets rid of our clock_gettime dependency for now */
    OS_GetLocalTime(&time);
    AbsTimeoutInMsec = (time.ticks / OS_TIME_TICKS_PER_MSEC) + ms;

    ts->tv_sec = AbsTimeoutInMsec / 1000;
    ts->tv_nsec = (AbsTimeoutInMsec % 1000 * 1000000);
    ts->tv_sec += ts->tv_nsec / 1000000000;
    ts->tv_nsec %= 1000000000;
}

/*******************************************************************************
* Exported Functions
*/
bool BPLib_QM_WaitQueueInit(BPLib_QM_WaitQueue_t* q, size_t el_size, size_t capacity)
{
    if ((q == NULL) || (el_size == 0) || (capacity < 2))
    {
        return false;
    }

    q->el_size = el_size;
    q->capacity = capacity;
    q->front = 0;
    q->rear = capacity - 1;
    q->size = 0;

    q->storage = calloc(capacity, el_size);
    if (q->storage == NULL)
    {
        fprintf(stderr, "calloc() for WaitQueue backing failed\n");
        return false;
    }

    // TODO: move to bplib_OS module
    pthread_mutex_init(&q->lock, NULL);
    pthread_cond_init(&q->cv_push, NULL);
    pthread_cond_init(&q->cv_pull, NULL);
    return true;
}

void BPLib_QM_WaitQueueDestroy(BPLib_QM_WaitQueue_t* q)
{
    if (q == NULL)
    {
        return;
    }

#ifdef BPLIB_LUNAR_TRACE
    uintptr_t expected = (uintptr_t)q;
    (void)atomic_compare_exchange_strong(&traced_queue, &expected, (uintptr_t)0);
#endif
    free(q->storage);
    q->storage = NULL;
    q->el_size = 0;
    q->capacity = 0;
    q->front = 0;
    q->rear = 0;
    q->size = 0;

    // TODO: move to bplib_OS module
    pthread_mutex_destroy(&q->lock);
    pthread_cond_destroy(&q->cv_push);
    pthread_cond_destroy(&q->cv_pull);
}

bool BPLib_QM_WaitQueueTryPush(BPLib_QM_WaitQueue_t* q, const void* item, int timeout_ms)
{
    struct timespec deadline;
    int rc;

#ifdef BPLIB_LUNAR_TRACE
    uint64_t ready = q && (uintptr_t)q == atomic_load(&traced_queue) ? lab_clock() : 0;
#endif
    if ((q == NULL) || (item == NULL))
    {
        return false;
    }

    ms_to_abstimeout((uint32_t)(timeout_ms), &deadline);
    pthread_mutex_lock(&q->lock);
    /**** Critical Section Begin ****/

    /* Wait for queue to be non-full */
    while (q->size == q->capacity)
    {
        rc = pthread_cond_timedwait(&q->cv_push, &q->lock, &deadline);
        if (rc != 0)
        {
            if (rc != ETIMEDOUT)
            {
                printf(" BPLib_QM_WaitQueueTryPush NON-TIMEOUT ERROR: %s\n", strerror(rc));
            }
            pthread_mutex_unlock(&q->lock);
            return false;
        }
    }

    /* Push an item */
    q->rear = (q->rear  + 1) % q->capacity;
    memcpy((void*)(((char *)q->storage) + (q->rear*q->el_size)), item, q->el_size);
    q->size++;
#ifdef BPLIB_LUNAR_TRACE
    if (ready) trace_item("orb_enqueue", item, q->size, ready);
#endif

    /* Notify other pulling threads that an item can be pulled. */
    pthread_cond_signal(&q->cv_pull);

    /**** Critical Section End ****/
    pthread_mutex_unlock(&q->lock);

    return true;
}

/** Consume one available item with the queue lock held. */
static void pull_locked(BPLib_QM_WaitQueue_t *q, void *ret_item)
{
    /* Pull an item */
    memcpy(ret_item, (void*)(((char *)q->storage) + (q->front*q->el_size)), q->el_size);
    q->size--;
#ifdef BPLIB_LUNAR_TRACE
    if ((uintptr_t)q == atomic_load(&traced_queue)) trace_item("orb_dequeue", ret_item, q->size, 0);
#endif
    q->front = (q->front + 1) % (q->capacity);

    /* Notify other pushing threads that an item can be pushed */
    pthread_cond_signal(&q->cv_push);
}

bool BPLib_QM_PushAdminJob(BPLib_QM_WaitQueue_t *normal, BPLib_QM_WaitQueue_t *admin,
                           const void *item, int timeout_ms)
{
    if (!normal || !admin || normal == admin || normal->el_size != admin->el_size ||
        !BPLib_QM_WaitQueueTryPush(admin, item, timeout_ms))
    {
        return false;
    }

    /* The admin lock is already released. Taking the worker wait mutex
     * closes the gap between checking both queues and entering the wait.
     * Never hold it while waiting for space in the admin queue. */
    pthread_mutex_lock(&normal->lock);
    pthread_cond_signal(&normal->cv_pull);
    pthread_mutex_unlock(&normal->lock);
    return true;
}

bool BPLib_QM_PullNextJob(BPLib_QM_WaitQueue_t *normal, BPLib_QM_WaitQueue_t *admin,
                          void *item, int timeout_ms)
{
    struct timespec deadline;
    bool found = false;

    if (!normal || !admin || normal == admin || normal->el_size != admin->el_size || !item)
    {
        return false;
    }

    if (timeout_ms > 0) ms_to_abstimeout((uint32_t)timeout_ms, &deadline);
    pthread_mutex_lock(&normal->lock);
    for (;;)
    {
        /* Only consumers nest locks, always normal then admin. */
        pthread_mutex_lock(&admin->lock);
        if (admin->size != 0)
        {
            pull_locked(admin, item);
            found = true;
        }
        pthread_mutex_unlock(&admin->lock);
        if (found) break;
        if (normal->size != 0)
        {
            pull_locked(normal, item);
            found = true;
            break;
        }

        if (timeout_ms == 0) break;
        int rc = timeout_ms < 0 ? pthread_cond_wait(&normal->cv_pull, &normal->lock)
                                : pthread_cond_timedwait(&normal->cv_pull, &normal->lock, &deadline);
        if (rc != 0) break;
    }
    pthread_mutex_unlock(&normal->lock);
    return found;
}

bool BPLib_QM_WaitQueueTryPull(BPLib_QM_WaitQueue_t* q, void* ret_item, int timeout_ms)
{
    struct timespec deadline;
    int rc;

    if ((q == NULL) || (ret_item == NULL))
    {
        return false;
    }

    ms_to_abstimeout((uint32_t)(timeout_ms), &deadline);
    pthread_mutex_lock(&q->lock);
    /**** Critical Section Begin ****/
 
    /* Wait for queue to be non-empty */
    while (q->size == 0)
    {
        rc = pthread_cond_timedwait(&q->cv_pull, &q->lock, &deadline);
        if (rc != 0)
        {
            if (rc != ETIMEDOUT)
            {
                printf(" BPLib_QM_WaitQueueTryPull NON-TIMEOUT ERROR: %s\n", strerror(rc));
            }
            pthread_mutex_unlock(&q->lock);
            return false;
        }
    }

    pull_locked(q, ret_item);

    /**** Critical Section End ****/
    pthread_mutex_unlock(&q->lock);

    return true;
}

bool BPLib_QM_WaitQueueIsEmpty(BPLib_QM_WaitQueue_t* q)
{
    bool IsEmpty;

    if (q == NULL)
    {
        return false;
    }

    pthread_mutex_lock(&q->lock);
    IsEmpty = (q->size == 0);
    pthread_mutex_unlock(&q->lock);

    return IsEmpty;
}

bool BPLib_QM_WaitQueueIsFull(BPLib_QM_WaitQueue_t* q)
{
    bool IsFull;

    if (q == NULL)
    {
        return false;
    }

    pthread_mutex_lock(&q->lock);
    IsFull = (q->size == q->capacity);
    pthread_mutex_unlock(&q->lock);

    return IsFull;
}
