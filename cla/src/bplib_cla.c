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

/* ======== */
/* Includes */
/* ======== */

#include "bplib_cla.h"
#include "bplib_cla_internal.h"
#include "bplib_bi.h"
#include "bplib_fwp.h"
#include "bplib_nc.h"
#include "bplib_stor.h"
#include "bplib_ct.h"
#include "bplib_inst.h"

/* =========== */
/* Global Data */
/* =========== */

volatile BPLib_CLA_ContactRunState_t BPLib_CLA_ContactRunStates[BPLIB_MAX_NUM_CONTACTS];

/* ==================== */
/* Function Definitions */
/* ==================== */

/* BPLib_CLA_Ingress - Received candidate bundles from CL */
BPLib_Status_t BPLib_CLA_Ingress(BPLib_Instance_t* Inst, uint32_t ContId, const void *Bundle, size_t Size, uint32_t Timeout)
{
    BPLib_Status_t Status;

    if ((Inst == NULL) || (Bundle == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    if (ContId >= BPLIB_MAX_NUM_CONTACTS)
    {
        return BPLIB_INVALID_CONT_ID_ERR;
    }

    /* Not a RFC 9171 bundle. Can be a control message or junk*/
    if (BPLib_CLA_IsAControlMsg((const uint8_t*)Bundle, Size))
    {
        /* Processes the control message and pass to BI*/
        Status = BPLib_CLA_ProcessControlMessage((BPLib_CLA_CtrlMsg_t*)Bundle);
    }
    else
    {        
        /* Receive a RFC 9171 bundle and pass it to BI */
        /* Note: An argument can be made to simply implement RecvFullBundleIn here
        * and do away with BI_RecvFullBundleIn()
        */
        Status = BPLib_BI_RecvFullBundleIn(Inst, Bundle, Size, ContId);

        if (Status == BPLIB_SUCCESS)
        {
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_RECEIVED, 1);
            BPLib_AS_IncrementRate(Inst, &BPLIB_EID_INSTANCE, BUNDLE_INGRESS_RATE_BITS_PER_SEC, Size * BPLIB_BITS_IN_BYTE);
            BPLib_AS_IncrementRate(Inst, &BPLIB_EID_INSTANCE, BUNDLE_INGRESS_RATE_BUNDLES_PER_SEC, 1);
        }
        else
        {
            BPLib_AS_IncrementRate(Inst, &BPLIB_EID_INSTANCE, BUNDLE_INGRESS_REJECT_RATE_BITS_PER_SEC, Size * BPLIB_BITS_IN_BYTE);
            BPLib_AS_IncrementRate(Inst, &BPLIB_EID_INSTANCE, BUNDLE_INGRESS_REJECT_RATE_BUNDLES_PER_SEC, 1);
        }
    }

    return Status;
}

/* BPLib_CLA_Egress - Receive bundles from BI and send bundles out to CL */
BPLib_Status_t BPLib_CLA_Egress(BPLib_Instance_t* Inst, uint32_t ContId, void *BundleOut,
                                size_t *Size, size_t BufLen, uint32_t Timeout)
{
    int64_t Ticket;
    BPLib_Status_t Status = BPLib_CLA_EgressBegin(Inst, ContId, BundleOut, Size, BufLen, Timeout, &Ticket);
    return Status == BPLIB_SUCCESS ? BPLib_CLA_EgressComplete(Inst, Ticket, true) : Status;
}

/** Pass the transport outcome to storage only after the transport lock is released. */
BPLib_Status_t BPLib_CLA_EgressComplete(BPLib_Instance_t *Inst, int64_t Ticket, bool Sent)
{
    return BPLib_STOR_CompleteEgress(Inst, Ticket, Sent);
}

/** Transfer the ephemeral reservation to the sender before freeing the encoded
 * bundle. On copy failure this function retains responsibility for cleanup. */
BPLib_Status_t BPLib_CLA_EgressBegin(BPLib_Instance_t *Inst, uint32_t ContId, void *BundleOut,
                                    size_t *Size, size_t BufLen, uint32_t Timeout, int64_t *Ticket)
{
    BPLib_Status_t     Status = BPLIB_SUCCESS;
    BPLib_Bundle_t    *Bundle = NULL;
    if (Ticket == NULL) return BPLIB_NULL_PTR_ERROR;
    *Ticket = 0;

    /* Null checks */
    if ((Inst == NULL) || (BundleOut == NULL) || (Size == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }
    else if (ContId >= BPLIB_MAX_NUM_CONTACTS)
    {
        *Size = 0;
        return BPLIB_INVALID_CONT_ID_ERR;
    }

    *Size = 0;

    /* Try to pull bundle from the duct using user-specified timeout. */
    Status = BPLib_QM_DuctPull(Inst, ContId, false, Timeout, &Bundle);
    if (Status == BPLIB_SUCCESS && Bundle != NULL)
    {
        /* Copy the bundle to the CLA buffer */
        Status = BPLib_BI_BlobCopyOut(Bundle, BundleOut, BufLen, Size);
        if (Status == BPLIB_SUCCESS)
        {
            *Ticket = Bundle->EgressTicket;
            BPLib_AS_Increment(BPLIB_EID_INSTANCE, BUNDLE_COUNT_FORWARDED, 1);
            BPLib_AS_IncrementRate(Inst, &BPLIB_EID_INSTANCE, BUNDLE_EGRESS_RATE_BITS_PER_SEC, *Size * BPLIB_BITS_IN_BYTE);
            BPLib_AS_IncrementRate(Inst, &BPLIB_EID_INSTANCE, BUNDLE_EGRESS_RATE_BUNDLES_PER_SEC, 1);
        }

        else
        {
            (void)BPLib_CLA_EgressComplete(Inst, Bundle->EgressTicket, false);
        }
        /* Free the bundle blocks */
        BPLib_MEM_BundleFree(&Inst->pool, Bundle);
    }

    if (Status == BPLIB_TIMEOUT)
    {
        Status = BPLIB_CLA_TIMEOUT;
    }

    return Status;
}

/* Validate Contacts table data */
BPLib_Status_t BPLib_CLA_ContactsTblValidateFunc(void *TblData)
{
    BPLib_CLA_ContactsTable_t *TblDataPtr = (BPLib_CLA_ContactsTable_t *)TblData;
    uint32_t ContId;
    uint32_t DestIdIdx;
    BPLib_EID_Pattern_t* TempEidArr[BPLIB_MAX_NUM_CONTACTS * BPLIB_MAX_CONTACT_DEST_EIDS];
    uint32_t ArrLen = 0;
    uint32_t ArrIdx1;
    uint32_t ArrIdx2;
    char EidStr[BPLIB_MAX_STR_LENGTH];

    for (ContId = 0; ContId < BPLIB_MAX_NUM_CONTACTS; ContId++)
    {
        /* Validate destination EIDs */
        for (DestIdIdx = 0; DestIdIdx < BPLIB_MAX_CONTACT_DEST_EIDS; DestIdIdx++)
        {
            /* Check only EIDs with a non-zero scheme */
            if (TblDataPtr->ContactSet[ContId].DestEIDs[DestIdIdx].Scheme != BPLIB_EID_SCHEME_RESERVED)
            {
                if (TblDataPtr->ContactSet[ContId].DestEIDs[DestIdIdx].Scheme == BPLIB_EID_SCHEME_DTN ||
                    !BPLib_EID_PatternIsValid(&TblDataPtr->ContactSet[ContId].DestEIDs[DestIdIdx]))
                {
                    return BPLIB_INVALID_CONFIG_ERR;
                }

                /* Copy pattern reference into flat array */
                TempEidArr[ArrLen] = &TblDataPtr->ContactSet[ContId].DestEIDs[DestIdIdx];
                ArrLen++;
            }
        }

        /* Validate retransmit timeout */
        if (TblDataPtr->ContactSet[ContId].RetransmitTimeout > BPLIB_MAX_RETRANSMIT_ALLOWED ||
            TblDataPtr->ContactSet[ContId].RetransmitTimeout < BPLIB_MIN_RETRANSMIT_ALLOWED)
        {
            return BPLIB_INVALID_CONFIG_ERR;
        }

        /* Validate CS time trigger */
        if (TblDataPtr->ContactSet[ContId].CSTimeTrigger > BPLIB_MAX_CS_TIME_TRIGGER_ALLOWED ||
            TblDataPtr->ContactSet[ContId].CSTimeTrigger < BPLIB_MIN_CS_TIME_TRIGGER_ALLOWED)
        {
            return BPLIB_INVALID_CONFIG_ERR;
        }

        /* Validate CS size trigger */
        if (TblDataPtr->ContactSet[ContId].CSSizeTrigger > BPLIB_MAX_CS_SIZE_TRIGGER_ALLOWED ||
            TblDataPtr->ContactSet[ContId].CSSizeTrigger < BPLIB_MIN_CS_SIZE_TRIGGER_ALLOWED)
        {
            return BPLIB_INVALID_CONFIG_ERR;
        }

        /* Custody signals must be generated at a faster rate than retransmissions */
        if (TblDataPtr->ContactSet[ContId].CSTimeTrigger > TblDataPtr->ContactSet[ContId].RetransmitTimeout)
        {
            return BPLIB_INVALID_CONFIG_ERR;
        }
    }

    /* Look for duplicate EIDs */
    for (ArrIdx1 = 0; ArrIdx1 < ArrLen; ArrIdx1++)
    {
        for (ArrIdx2 = 0; ArrIdx2 < ArrIdx1; ArrIdx2++)
        {
            if (BPLib_EID_PatternsAreMatch(TempEidArr[ArrIdx1], TempEidArr[ArrIdx2]))
            {
                BPLib_EID_GetPatternString(TempEidArr[ArrIdx1], EidStr, BPLIB_MAX_STR_LENGTH);
                BPLib_EM_SendEvent(BPLIB_CLA_DUPLICATE_EIDS_WRN_EID, BPLib_EM_EventType_WARNING,
                                    "Duplicate destination EIDs detected in contact table, %s.",
                                    EidStr);
            }
        }
    }

    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_CLA_ContactSetup(BPLib_Instance_t *Inst, uint32_t ContactId)
{
    /*
    1) Checks if path is available for assignment
    2) Assigns an instance of BI and CLA
    3) Configures assigned instances of BI, CT, EBP, CLA based on configuration
    4) Registers CLA with Storage given the table configuration (Path ID, EID map)
    */

    BPLib_Status_t              Status;
    BPLib_CLA_ContactRunState_t RunState;

    if (ContactId < BPLIB_MAX_NUM_CONTACTS)
    {
        (void) BPLib_CLA_GetContactRunState(ContactId, &RunState); /* Ignore return since ContactId is already valid */

        if (RunState == BPLIB_CLA_TORNDOWN)
        { 
            /* Contact has been not been setup if the state is anything other than torn down */
            
            BPLib_NC_ReaderLock();
            if (BPLib_NC_ConfigPtrs.ContactsConfigPtr == NULL)
            {
                return BPLIB_NULL_PTR_ERROR;
            }

            memcpy(&Inst->ContCtxt[ContactId].Config, 
                &BPLib_NC_ConfigPtrs.ContactsConfigPtr->ContactSet[ContactId], sizeof(BPLib_CLA_ContactsSet_t));
            BPLib_NC_ReaderUnlock();

            Status = BPLib_STOR_SetNewRetransmitTrigger(Inst, ContactId);            
            if (Status != BPLIB_SUCCESS)
            {
                BPLib_EM_SendEvent(BPLIB_CLA_RESET_TRIGGERS_DBG_EID, BPLib_EM_EventType_DEBUG,
                                    "Setting new retransmission triggers for stored bundles on contact %d failed, Status = %d.",
                                    ContactId, Status);                
            }
            else
            {
                Status = BPLib_FWP_ProxyCallbacks.BPA_CLAP_ContactSetup(ContactId);

                if (Status == BPLIB_SUCCESS)
                {
                    (void) BPLib_CLA_SetContactRunState(ContactId, BPLIB_CLA_SETUP); /* Ignore return since pre-call run state is valid */
                }                
            }
        }
        else if (RunState == BPLIB_CLA_SETUP)
        {
            Status = BPLIB_SUCCESS;
            BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID,
                                BPLib_EM_EventType_DEBUG,
                                "Contact with ID #%d is already set up",
                                ContactId);
        }
        else
        {
            Status = BPLIB_CLA_INCORRECT_STATE;
            BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID,
                                BPLib_EM_EventType_DEBUG,
                                "Contact with ID #%d must be torndown",
                                ContactId);
        }
    }
    else
    {
        Status = BPLIB_INVALID_CONT_ID_ERR;
        BPLib_EM_SendEvent(BPLIB_CLA_INVALID_CONTACT_ID_DBG_EID,
                            BPLib_EM_EventType_DEBUG,
                            "Contact ID must be less than %d, given %d",
                            BPLIB_MAX_NUM_CONTACTS,
                            ContactId);
    }

    return Status;
}

/** Start a configured or stopped contact and assign its custody sequence stream.
 * Publish the started state only after both succeed; stop the transport again
 * if sequence allocation fails. */
BPLib_Status_t BPLib_CLA_ContactStart(BPLib_Instance_t *Inst, uint32_t ContactId)
{
    BPLib_Status_t              Status;
    BPLib_CLA_ContactRunState_t RunState;

    if (ContactId >= BPLIB_MAX_NUM_CONTACTS)
    {
        BPLib_EM_SendEvent(BPLIB_CLA_INVALID_CONTACT_ID_DBG_EID,
                            BPLib_EM_EventType_DEBUG,
                            "Contact ID %d is invalid",
                            ContactId);
        return BPLIB_INVALID_CONT_ID_ERR;
    }

    (void) BPLib_CLA_GetContactRunState(ContactId, &RunState); /* Ignore return status since ContactId is valid */

    if (RunState == BPLIB_CLA_SETUP || RunState == BPLIB_CLA_STOPPED)
    { /* Contact must be set up before running */
        Status = BPLib_FWP_ProxyCallbacks.BPA_CLAP_ContactStart(ContactId);
        if (Status == BPLIB_SUCCESS)
        {
            Status = BPLib_CT_AssignSeqCounter(Inst, ContactId);
            if (Status != BPLIB_SUCCESS)
            {
                (void) BPLib_FWP_ProxyCallbacks.BPA_CLAP_ContactStop(ContactId);
                return Status;
            }

            (void) BPLib_CLA_SetContactRunState(ContactId, BPLIB_CLA_STARTED); /* Ignore return since pre-call run state is valid */
        }
    }
    else if (RunState == BPLIB_CLA_STARTED)
    {
        Status = BPLIB_SUCCESS;
        BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID,
                            BPLib_EM_EventType_DEBUG,
                            "Contact with ID #%d is already started",
                            ContactId);
    }
    else
    {
        Status = BPLIB_CLA_INCORRECT_STATE;
        BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID,
                            BPLib_EM_EventType_DEBUG,
                            "Contact with ID #%d must be setup before starting",
                            ContactId);
    }

    return Status;
}

BPLib_Status_t BPLib_CLA_ContactStop(BPLib_Instance_t* Instance, uint32_t ContactId)
{
    BPLib_Status_t              Status;
    BPLib_CLA_ContactRunState_t RunState;
    uint8_t                     OpenCcsCtrl;

    if (ContactId < BPLIB_MAX_NUM_CONTACTS)
    {
        (void) BPLib_CLA_GetContactRunState(ContactId, &RunState); /* Ignore return status since ContactId is valid */
        if (RunState == BPLIB_CLA_STARTED)
        {
            Status = BPLib_FWP_ProxyCallbacks.BPA_CLAP_ContactStop(ContactId);
            if (Status == BPLIB_SUCCESS)
            {
                /* Send all remaining open CCSs */
                for (OpenCcsCtrl = 0; OpenCcsCtrl < BPLIB_CT_MAX_OPEN_CCS; OpenCcsCtrl++)
                {
                    if (Instance->Ct.OpenCcss[OpenCcsCtrl].InProgress &&
                        Instance->Ct.OpenCcss[OpenCcsCtrl].ContactId == ContactId)
                    {
                        BPLib_CT_BuildAndSendOpenCcs(Instance, &(Instance->Ct.OpenCcss[OpenCcsCtrl]));
                    }
                }

                (void) BPLib_CLA_SetContactRunState(ContactId, BPLIB_CLA_STOPPED); /* Ignore return since pre-call run state is valid */
            }
        }
        else if (RunState == BPLIB_CLA_STOPPED)
        {
            Status = BPLIB_SUCCESS;
            BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID,
                                BPLib_EM_EventType_DEBUG,
                                "Contact with ID #%d is already stopped",
                                ContactId);
        }
        else
        {
            Status = BPLIB_CLA_INCORRECT_STATE;
            BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID,
                                BPLib_EM_EventType_DEBUG,
                                "Contact with ID #%d must be started first",
                                ContactId);
        }
    }
    else
    {
        Status = BPLIB_INVALID_CONT_ID_ERR;
        BPLib_EM_SendEvent(BPLIB_CLA_INVALID_CONTACT_ID_DBG_EID,
                            BPLib_EM_EventType_DEBUG,
                            "Contact ID %d is invalid",
                            ContactId);
    }

    return Status;
}

BPLib_Status_t BPLib_CLA_ContactTeardown(BPLib_Instance_t *Inst, uint32_t ContactId)
{
    BPLib_Status_t              Status;
    BPLib_CLA_ContactRunState_t RunState;
    BPLib_Bundle_t             *Bundle;

    if (Inst == NULL)
    {
        return BPLIB_NULL_PTR_ERROR;
    }
    
    if (ContactId >= BPLIB_MAX_NUM_CONTACTS)
    {
        BPLib_EM_SendEvent(BPLIB_CLA_INVALID_CONTACT_ID_DBG_EID, BPLib_EM_EventType_DEBUG,
                           "Contact ID %d is invalid", ContactId);
        
        return BPLIB_INVALID_CONT_ID_ERR;
    }
    
    (void) BPLib_CLA_GetContactRunState(ContactId, &RunState); /* Ignore return status since ContactId is valid */

    /* Contact state should be either set up or stopped */
    if (RunState == BPLIB_CLA_TORNDOWN)
    {
        BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID, BPLib_EM_EventType_DEBUG,
                            "Contact with ID #%d Contact is already torn down",
                            ContactId);

        return BPLIB_SUCCESS;
    }
    else if (RunState != BPLIB_CLA_STOPPED && RunState != BPLIB_CLA_SETUP) 
    {
        BPLib_EM_SendEvent(BPLIB_CLA_CONTACT_NO_STATE_CHG_DBG_EID, BPLib_EM_EventType_DEBUG,
                            "Contact with ID #%d needs to be stopped or set up first",
                            ContactId);

        return BPLIB_CLA_INCORRECT_STATE;
    }

    /* Only noncustodial traffic may lack a durable copy. */
    while (BPLib_QM_WaitQueueTryPull(&Inst->ContactEgressJobs[ContactId], &Bundle, QM_NO_WAIT))
    {
        /* A queued retry can outlive its durable row. Release any volatile
         * reservation, but never reinsert previously accepted custody. */
        if (Bundle->EgressTicket != 0 || Bundle->Meta.IsCustodial)
        {
            if (Bundle->EgressTicket != 0)
                (void)BPLib_CLA_EgressComplete(Inst, Bundle->EgressTicket, false);
            BPLib_MEM_BundleFree(&Inst->pool, Bundle);
            continue;
        }

        Status = BPLib_STOR_StoreBundle(Inst, Bundle);

        if (Status != BPLIB_SUCCESS)
        {
            BPLib_EM_SendEvent(BPLIB_CLA_REMOVE_QUEUE_FLUSH_DGB_EID, BPLib_EM_EventType_DEBUG,
                                "Contact with ID #%d failed to push a bundle back to storage, Status = %d",
                                ContactId, Status);

            /* This is still considered a successful contact-teardown, just with some bundle loss */
        }
    }

    /* Clear relevant load batch. Ignore return code since we've already done a null check */
    (void) BPLib_STOR_LoadBatch_Reset(&Inst->BundleStorage.ContactLoadBatches[ContactId]);

    /* Do any framework-specific operations */
    BPLib_FWP_ProxyCallbacks.BPA_CLAP_ContactTeardown(ContactId);
    
    (void) BPLib_CLA_SetContactRunState(ContactId, BPLIB_CLA_TORNDOWN); /* Ignore return since pre-call run state is valid */

    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_CLA_GetContactRunState(uint32_t ContactId, BPLib_CLA_ContactRunState_t* ReturnState)
{
    if (ReturnState == NULL)
    {
        return BPLIB_NULL_PTR_ERROR;
    }
    
    if (ContactId < BPLIB_MAX_NUM_CONTACTS)
    {
        *ReturnState = BPLib_CLA_ContactRunStates[ContactId];
        return BPLIB_SUCCESS;
    }
    else
    {
        *ReturnState = BPLIB_CLA_EXITED;
        return BPLIB_INVALID_CONT_ID_ERR;
    }
}

/** Update the runtime state for a valid contact ID. Callers enforce the allowed transition for
 * their operation. */
BPLib_Status_t BPLib_CLA_SetContactRunState(uint32_t ContactId, BPLib_CLA_ContactRunState_t RunState)
{
    BPLib_Status_t Status;

    if (ContactId < BPLIB_MAX_NUM_CONTACTS)
    {
        BPLib_CLA_ContactRunStates[ContactId] = RunState;
        Status = BPLIB_SUCCESS;
    }
    else
    {
        Status = BPLIB_INVALID_CONT_ID_ERR;
    }

    return Status;
}
