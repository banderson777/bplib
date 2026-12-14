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
#include "bplib_qm_job.h"
#include "bplib_qm.h"
#include "bplib_qm_waitqueue.h"
#include "bplib_bi.h"
#include "bplib_as.h"
#include "bplib_eid.h"
#include "bplib_nc.h"
#include "bplib_ebp.h"
#include "bplib_ct.h"
#include "bplib_inst.h"
#include "bplib_stor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*******************************************************************************
 * Job Functions - These are the entry points to jobs being run within QM.
*/
static BPLib_QM_JobState_t ContactIn_EBP(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    return CONTACT_IN_EBP_TO_CT;
}

static BPLib_QM_JobState_t ContactIn_CT(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    BPLib_Status_t Status;
    BPLib_QM_JobState_t JobState;
    bool DoCustody;

    DoCustody = (bool) BPLib_NC_GetNodeConfigValue(PARAM_SUPPORT_CUSTODY);

    if (DoCustody == false)
    {
        /* Don't do any custody operations, just pass bundles through */
        JobState = CONTACT_IN_CT_TO_STOR;
    }
    /* Check whether the bundle is an administrative record destined for this node */
    else if ((Bundle->blocks.PrimaryBlock.BundleProcFlags & BPLIB_BUNDLE_PROC_ADMIN_RECORD_FLAG) &&
        BPLib_EID_IsMatch(&(Bundle->blocks.PrimaryBlock.DestEID), &BPLIB_EID_INSTANCE))
    {
        /* Only record type 13 carries custody dispositions. Other records
         * share the storage union but must never authorize a release. */
        if (Bundle->blocks.AdminRecordPayload &&
            Bundle->blocks.AdminRecordPayload->AdminRecordType == BPLib_CT_CcsRecordTypeCode)
            Status = BPLib_CT_ProcessCcs(Inst, &(Bundle->blocks.AdminRecordPayload->AdminRecordBody.CCS));

        BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DELETED, 1);
        BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DISCARDED, 1);
        BPLib_MEM_BundleFree(&Inst->pool, Bundle);
        
        JobState = BUNDLE_FREED;
    }
    else
    {
        Status = BPLib_CT_ProcessNewBundle(Inst, Bundle);

        if (Status != BPLIB_SUCCESS)
        {
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DELETED, 1);
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DISCARDED, 1);
            BPLib_MEM_BundleFree(&Inst->pool, Bundle);

            JobState = BUNDLE_FREED;
        }
        else
        {
            JobState = CONTACT_IN_CT_TO_STOR;
        }
    }
    
    return JobState;
}

static BPLib_QM_JobState_t ContactOut_CT(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    BPLib_Status_t Status;
    BPLib_QM_JobState_t JobState = CONTACT_OUT_CT_TO_EBP;
    bool DoCustody;

    DoCustody = (bool) BPLib_NC_GetNodeConfigValue(PARAM_SUPPORT_CUSTODY);

    if (DoCustody == true)
    {
        Status = BPLib_CT_UpdateBundle(Inst, Bundle);

        if (Status != BPLIB_SUCCESS)
        {
            /* No buffer reaches the CLA if CT rejects the dequeued copy. */
            (void)BPLib_STOR_CompleteEgress(Inst, Bundle->EgressTicket, false);
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DELETED, 1);
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DISCARDED, 1);
            BPLib_MEM_BundleFree(&Inst->pool, Bundle);

            JobState = BUNDLE_FREED;
        }
    }
    /* Else, don't do any custody operations, just pass bundles through */

    return JobState;
}

static BPLib_QM_JobState_t ContactOut_EBP(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    BPLib_Status_t Status;

    Status = BPLib_EBP_UpdateExtensionBlocks(Bundle);

    if (Status != BPLIB_SUCCESS)
    {
        BPLib_EM_SendEvent(BPLIB_QM_EBP_OUT_ERR_EID, BPLib_EM_EventType_ERROR,
                "Error updating extension blocks, Status = %d.", Status);
    }

    return CONTACT_OUT_EBP_TO_BI;
}

static BPLib_QM_JobState_t ContactOut_BI(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    return NO_NEXT_STATE;
}

static BPLib_QM_JobState_t ChannelIn_EBP(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    return CHANNEL_IN_EBP_TO_CT;
}

static BPLib_QM_JobState_t ChannelIn_CT(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    BPLib_Status_t Status;
    BPLib_QM_JobState_t JobState = CHANNEL_IN_CT_TO_STOR;
    bool DoCustody;

    DoCustody = (bool) BPLib_NC_GetNodeConfigValue(PARAM_SUPPORT_CUSTODY);


    if (DoCustody)
    {
        Status = BPLib_CT_ProcessNewBundle(Inst, Bundle);

        if (Status != BPLIB_SUCCESS)
        {
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DELETED, 1);
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DISCARDED, 1);
            BPLib_MEM_BundleFree(&Inst->pool, Bundle);

            JobState = BUNDLE_FREED;
        }
    }

    return JobState;
}

static BPLib_QM_JobState_t ChannelOut_CT(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    BPLib_Status_t Status;
    BPLib_QM_JobState_t JobState = CHANNEL_OUT_CT_TO_EBP;
    bool    DoCustody;

    DoCustody = (bool) BPLib_NC_GetNodeConfigValue(PARAM_SUPPORT_CUSTODY);

    if (DoCustody)
    {
        Status = BPLib_CT_CompleteDelivery(Inst, Bundle);

        if (Status != BPLIB_SUCCESS)
        {
            BPLib_EM_SendEvent(BPLIB_QM_CT_OUT_ERR_EID, BPLib_EM_EventType_ERROR,
                    "Error occurred when completing the delivery of a custodial bundle, Status =%d", Status);
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DELETED, 1);
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DISCARDED, 1);
            BPLib_MEM_BundleFree(&Inst->pool, Bundle);

            JobState = BUNDLE_FREED;
        }
    }

    return JobState;
}

static BPLib_QM_JobState_t ChannelOut_EBP(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    return CHANNEL_OUT_EBP_TO_PI;
}

static BPLib_QM_JobState_t ChannelOut_PI(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    return NO_NEXT_STATE;
}

static BPLib_QM_JobState_t STOR_Router(BPLib_Instance_t* Inst, BPLib_Bundle_t* Bundle)
{
    int i, j;
    BPLib_EID_t* DestEID;
    BPLib_CLA_ContactRunState_t ContactState;

    /* Default to garbage values */
    Bundle->Meta.RetransmitTime = BPLIB_NO_RETRANSMIT_TRIGGER;
    Bundle->Meta.EgressID = BPLIB_MAX_NUM_CONTACTS;

    /* For build 7.0 our ingress route strategy is as follows:
    ** - If the bundle is local, forward to the channel immediatley
    ** - If the bundle is for an available contact, deliver without storing
    ** - If the bundle if for an un-available contact or channel, store
    */
    DestEID = &Bundle->blocks.PrimaryBlock.DestEID;
    if (BPLib_EID_NodeIsMatch(DestEID, &BPLIB_EID_INSTANCE))
    {
        /* Go through each channel and find a match */
        for (i = 0; i < BPLIB_MAX_NUM_CHANNELS; i++)
        {
            if (Inst->ChanCtxt[i].Config.LocalServiceNumber == DestEID->Service)
            {
                if (BPLib_PI_GetRegistrationState(Inst, i) == BPLIB_PI_PASSIVE_ABANDON)
                {
                    /* Reject custodial bundles */
                    if (Bundle->Meta.IsCustodial)
                    {
                        (void) BPLib_CT_SignalCustody(Inst, Bundle, BPLib_CT_CustodyRefused, false);
                    }

                    BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DELETED, 1);
                    BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_DISCARDED, 1);
                    BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_ABANDONED, 1);
                    
                    BPLib_MEM_BundleFree(&Inst->pool, Bundle);
                    
                    return BUNDLE_FREED;
                }
                else if (BPLib_NC_GetAppState(i) == BPLIB_NC_APP_STATE_STARTED && 
                    BPLib_PI_GetRegistrationState(Inst, i) == BPLIB_PI_ACTIVE)
                {
                    /* We have a channel we can deliver to: forward without storing */
                    Bundle->Meta.EgressID = i;

                    /* Accept custodial bundles */
                    if (Bundle->Meta.IsCustodial)
                    {
                        (void) BPLib_CT_SignalCustody(Inst, Bundle, BPLib_CT_CustodyAccepted, false);
                    }

                    BPLib_QM_WaitQueueTryPush(&(Inst->ChannelEgressJobs[Bundle->Meta.EgressID]), 
                                                 &Bundle, QM_WAIT_FOREVER);
                    return NO_NEXT_STATE;
                }
            }
        }
    }
    else
    {
        /* Iterate through the contacts: this is very slow. */
        for (i = 0; i < BPLIB_MAX_NUM_CONTACTS; i++)
        {
            /* Contact ID is valid here, so we can ignore the error status of the function */
            (void) BPLib_CLA_GetContactRunState(i, &ContactState);

            /* Custodial bundles */
            if (Bundle->Meta.IsCustodial && ContactState != BPLIB_CLA_TORNDOWN)
            {
                for (j = 0; j < BPLIB_MAX_CONTACT_DEST_EIDS; j++)
                {
                    /* Retransmission triggers get applied in all cases except contact torndown */
                    if (BPLib_EID_PatternIsMatch(DestEID, &Inst->ContCtxt[i].Config.DestEIDs[j]))
                    {
                        if (ContactState == BPLIB_CLA_STARTED)
                        {
                            Bundle->Meta.EgressID = i;
                        }
                        
                        Bundle->Meta.RetransmitTime = Inst->ContCtxt[i].Config.RetransmitTimeout;
                        
                        break;
                    }
                }
            }
            /* Noncustodial bundles */
            else if (Bundle->Meta.IsCustodial == false && ContactState == BPLIB_CLA_STARTED)
            {
                for (j = 0; j < BPLIB_MAX_CONTACT_DEST_EIDS; j++)
                {
                    if (BPLib_EID_PatternIsMatch(DestEID, &Inst->ContCtxt[i].Config.DestEIDs[j]))
                    {
                        /* We have a contact we can deliver to: forward without storing */
                        Bundle->Meta.EgressID = i;
                        BPLib_QM_WaitQueueTryPush(&(Inst->ContactEgressJobs[Bundle->Meta.EgressID]), 
                                                                &Bundle, QM_WAIT_FOREVER);
                        return NO_NEXT_STATE;
                    }
                }
            }
        }
    }

    /* Either no egress path was found or the bundle was custodial and must be stored */
    BPLib_STOR_StoreBundle(Inst, Bundle);
    
    return NO_NEXT_STATE;
}

/*******************************************************************************
 * JobState_t to JobFunc_t mapping
*/
static const BPLib_QM_JobFunc_t job_funcs[NUM_GENWORKER_STATES] =
{
    [CONTACT_IN_BI_TO_EBP] = ContactIn_EBP,
    [CONTACT_IN_EBP_TO_CT] = ContactIn_CT,
    [CONTACT_IN_CT_TO_STOR] = STOR_Router,
    [CONTACT_OUT_STOR_TO_CT] = ContactOut_CT,
    [CONTACT_OUT_CT_TO_EBP] = ContactOut_EBP,
    [CONTACT_OUT_EBP_TO_BI] = ContactOut_BI,
    [CHANNEL_IN_PI_TO_EBP] = ChannelIn_EBP,
    [CHANNEL_IN_EBP_TO_CT] = ChannelIn_CT,
    [CHANNEL_IN_CT_TO_STOR] = STOR_Router,
    [CHANNEL_OUT_STOR_TO_CT] = ChannelOut_CT,
    [CHANNEL_OUT_CT_TO_EBP] = ChannelOut_EBP,
    [CHANNEL_OUT_EBP_TO_PI] = ChannelOut_PI,
};

BPLib_QM_JobFunc_t BPLib_QM_JobLookup(BPLib_QM_JobState_t job_state)
{
    if (job_state < NUM_GENWORKER_STATES)
    {
        return job_funcs[job_state];
    }
    /* Placing this here avoids performing the check for each job */
    fprintf(stderr, "Warning: Returning NULL from BPLib_QM_JobLookup\n");
    return NULL;
}
