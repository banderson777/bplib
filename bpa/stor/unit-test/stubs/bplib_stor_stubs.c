/* Local integration modifications (banderson777, 2026); see LOCAL_CHANGES.md. */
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

/**
 * @file
 *
 * Auto-Generated stub implementations for functions defined in bplib_stor header
 */

#include "bplib_stor.h"
#include "utgenstub.h"

BPLib_StorageHkTlm_Payload_t BPLib_STOR_StoragePayload;

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_AddToCustodialUpdateBatch()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_AddToCustodialUpdateBatch(BPLib_Instance_t *Inst, uint32_t BundleId, BPLib_CT_StorOp_t Op)
{
    UT_GenStub_AddParam(BPLib_STOR_AddToCustodialUpdateBatch, BPLib_Instance_t *, Inst);
    UT_GenStub_AddParam(BPLib_STOR_AddToCustodialUpdateBatch, uint32_t, BundleId);
    UT_GenStub_AddParam(BPLib_STOR_AddToCustodialUpdateBatch, BPLib_CT_StorOp_t, Op);

    UT_GenStub_SetupReturnBuffer(BPLib_STOR_AddToCustodialUpdateBatch, BPLib_Status_t);
    UT_GenStub_Execute(BPLib_STOR_AddToCustodialUpdateBatch, Basic, NULL);
    return UT_GenStub_GetReturnValue(BPLib_STOR_AddToCustodialUpdateBatch, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_Cleanup()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_Cleanup(BPLib_Instance_t *Inst)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_Cleanup, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_Cleanup, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_Cleanup, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_Cleanup, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_Destroy()
 * ----------------------------------------------------
 */
void BPLib_STOR_Destroy(BPLib_Instance_t *Inst)
{
    UT_GenStub_AddParam(BPLib_STOR_Destroy, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_Destroy, Basic, NULL);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_Egress()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_Egress(BPLib_Instance_t *Instance, size_t MaxBundles)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_Egress, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_Egress, BPLib_Instance_t *, Instance);
    UT_GenStub_AddParam(BPLib_STOR_Egress, size_t, MaxBundles);

    UT_GenStub_Execute(BPLib_STOR_Egress, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_Egress, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_EgressForID()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_EgressForID(BPLib_Instance_t *Inst, uint32_t EgressID, bool LocalDelivery,
                                      size_t *NumEgressed)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_EgressForID, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_EgressForID, BPLib_Instance_t *, Inst);
    UT_GenStub_AddParam(BPLib_STOR_EgressForID, uint32_t, EgressID);
    UT_GenStub_AddParam(BPLib_STOR_EgressForID, bool, LocalDelivery);
    UT_GenStub_AddParam(BPLib_STOR_EgressForID, size_t *, NumEgressed);

    UT_GenStub_Execute(BPLib_STOR_EgressForID, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_EgressForID, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_FlushPending()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_FlushPending(BPLib_Instance_t *Inst)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_FlushPending, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_FlushPending, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_FlushPending, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_FlushPending, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_GarbageCollect()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_GarbageCollect(BPLib_Instance_t *Inst)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_GarbageCollect, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_GarbageCollect, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_GarbageCollect, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_GarbageCollect, BPLib_Status_t);
}

/** Record a bounded reclaim request and return the configured test status. */
BPLib_Status_t BPLib_STOR_ReclaimReleased(BPLib_Instance_t *Inst)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_ReclaimReleased, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_ReclaimReleased, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_ReclaimReleased, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_ReclaimReleased, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_Init()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_Init(BPLib_Instance_t *Inst)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_Init, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_Init, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_Init, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_Init, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_IsIngressEgressActive()
 * ----------------------------------------------------
 */
bool BPLib_STOR_IsIngressEgressActive(BPLib_Instance_t *Inst)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_IsIngressEgressActive, bool);

    UT_GenStub_AddParam(BPLib_STOR_IsIngressEgressActive, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_IsIngressEgressActive, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_IsIngressEgressActive, bool);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_SetLastActiveTime()
 * ----------------------------------------------------
 */
void BPLib_STOR_SetLastActiveTime(BPLib_Instance_t *Inst)
{
    UT_GenStub_AddParam(BPLib_STOR_SetLastActiveTime, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_SetLastActiveTime, Basic, NULL);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_SetNewRetransmitTrigger()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_SetNewRetransmitTrigger(BPLib_Instance_t *Inst, uint32_t ContactId)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_SetNewRetransmitTrigger, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_SetNewRetransmitTrigger, BPLib_Instance_t *, Inst);
    UT_GenStub_AddParam(BPLib_STOR_SetNewRetransmitTrigger, uint32_t, ContactId);

    UT_GenStub_Execute(BPLib_STOR_SetNewRetransmitTrigger, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_SetNewRetransmitTrigger, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_StorageTblValidateFunc()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_StorageTblValidateFunc(void *TblData)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_StorageTblValidateFunc, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_StorageTblValidateFunc, void *, TblData);

    UT_GenStub_Execute(BPLib_STOR_StorageTblValidateFunc, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_StorageTblValidateFunc, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_StoreBundle()
 * ----------------------------------------------------
 */
BPLib_Status_t BPLib_STOR_StoreBundle(BPLib_Instance_t *Inst, BPLib_Bundle_t *Bundle)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_StoreBundle, BPLib_Status_t);

    UT_GenStub_AddParam(BPLib_STOR_StoreBundle, BPLib_Instance_t *, Inst);
    UT_GenStub_AddParam(BPLib_STOR_StoreBundle, BPLib_Bundle_t *, Bundle);

    UT_GenStub_Execute(BPLib_STOR_StoreBundle, Basic, NULL);

    return UT_GenStub_GetReturnValue(BPLib_STOR_StoreBundle, BPLib_Status_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_UpdateCustodialBundles()
 * ----------------------------------------------------
 */
void BPLib_STOR_UpdateCustodialBundles(BPLib_Instance_t *Inst)
{
    UT_GenStub_AddParam(BPLib_STOR_UpdateCustodialBundles, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_UpdateCustodialBundles, Basic, NULL);
}

/*
 * ----------------------------------------------------
 * Generated stub function for BPLib_STOR_UpdateHkPkt()
 * ----------------------------------------------------
 */
void BPLib_STOR_UpdateHkPkt(BPLib_Instance_t *Inst)
{
    UT_GenStub_AddParam(BPLib_STOR_UpdateHkPkt, BPLib_Instance_t *, Inst);

    UT_GenStub_Execute(BPLib_STOR_UpdateHkPkt, Basic, NULL);
}

/** Expose the submitted custody batch to the test framework without writing SQLite. */
BPLib_Status_t BPLib_STOR_CommitCustodyBatch(BPLib_Instance_t *Inst, BPLib_STOR_CtUpdateBatch_t *Batch)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_CommitCustodyBatch, BPLib_Status_t);
    UT_GenStub_AddParam(BPLib_STOR_CommitCustodyBatch, BPLib_Instance_t *, Inst);
    UT_GenStub_AddParam(BPLib_STOR_CommitCustodyBatch, BPLib_STOR_CtUpdateBatch_t *, Batch);
    UT_GenStub_Execute(BPLib_STOR_CommitCustodyBatch, Basic, NULL);
    return UT_GenStub_GetReturnValue(BPLib_STOR_CommitCustodyBatch, BPLib_Status_t);
}

/** Let isolated CLA and queue tests record the result of each send attempt. */
BPLib_Status_t BPLib_STOR_CompleteEgress(BPLib_Instance_t *Inst, int64_t Ticket, bool Sent)
{
    UT_GenStub_SetupReturnBuffer(BPLib_STOR_CompleteEgress, BPLib_Status_t);
    UT_GenStub_AddParam(BPLib_STOR_CompleteEgress, BPLib_Instance_t *, Inst);
    UT_GenStub_AddParam(BPLib_STOR_CompleteEgress, int64_t, Ticket);
    UT_GenStub_AddParam(BPLib_STOR_CompleteEgress, bool, Sent);
    UT_GenStub_Execute(BPLib_STOR_CompleteEgress, Basic, NULL);
    return UT_GenStub_GetReturnValue(BPLib_STOR_CompleteEgress, BPLib_Status_t);
}
