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

#ifndef BPLIB_CLA_H
#define BPLIB_CLA_H

/* ======== */
/* Includes */
/* ======== */

#include <stdio.h>

#include "bplib_api_types.h"
#include "bplib_eventids.h"
#include "bplib_cfg.h"
#include "bplib_eid.h"
#include "bplib_qm.h"
#include "bplib_em.h"

/* ======== */
/* Typedefs */
/* ======== */

/* There are 4 types of control message types, received from CL*/
typedef enum
{
    SentIt           = 0, /* LTP Only, CL sends out */
    SessionComplete  = 1, /* For LTP, Other end received */
    SessionCancelled = 2, /* Session is cancelled, do nothing */
    SessionStarted   = 3  /* Session started, do nothing */
}BPLib_CLA_CtrlMsgTypes_t;

typedef enum
{
    BPLib_UDP_CLA = 0,
    BPLib_TCP_CLA = 1,
    BPLib_EPP_CLA = 2,
    BPLib_LTP_CLA = 3,
    BPLib_SB_CLA  = 4,
    BPLib_SPP_CLA = 5,
} BPLib_CLA_Type_t;

typedef struct
{
    char             CtrlMsgTag[8]; /* "BPNMSG" */
    uint32_t         SessionID;
    uint32_t         BundleID;
    BPLib_CLA_Type_t ClaType;
    uint8_t          MsgTypes;
} BPLib_CLA_CtrlMsg_t;

typedef enum
{
    BPLIB_CLA_TORNDOWN = 0, /* Default to torn down */
    BPLIB_CLA_SETUP    = 1,
    BPLIB_CLA_STARTED  = 2,
    BPLIB_CLA_STOPPED  = 3,
    BPLIB_CLA_EXITED   = 4
} BPLib_CLA_ContactRunState_t;

/**
 * \brief Contacts Configuration
 */
typedef struct
{
    BPLib_EID_Pattern_t DestEIDs[BPLIB_MAX_CONTACT_DEST_EIDS];
    BPLib_CLA_Type_t    CLAType;

    char                ClaInAddr[BPLIB_MAX_IP_LENGTH];
    char                ClaOutAddr[BPLIB_MAX_IP_LENGTH];
    uint16_t            ClaInPort;
    uint16_t            ClaOutPort;

    uint32_t            RetransmitTimeout;
    uint32_t            CSTimeTrigger;
    uint32_t            CSSizeTrigger;

    size_t              IngressBitsPerCycle;
    size_t              EgressBitsPerCycle;

    /* Managed space packet channel. Rebuild all mission contact tables. */
    uint16_t            SppApid;
    uint8_t             SppType;
  } BPLib_CLA_ContactsSet_t;

typedef struct
{
    BPLib_CLA_ContactsSet_t ContactSet[BPLIB_MAX_NUM_CONTACTS];
} BPLib_CLA_ContactsTable_t;

/**
** \brief Context information for each contact
*/
typedef struct 
{
    BPLib_CLA_ContactsSet_t Config;
} BPLib_CLA_ContCtxt_t;

/* =================== */
/* Function Prototypes */
/* =================== */

/* CLA I/O (bundle data units) */

/**
 * \brief CLA Ingress function
 *
 *  \par Description
 *       Receive bundle from CL and pass it Bundle Interface
 *
 *  \par Assumptions, External Events, and Notes:
 *       None
 *
 *  \param[in] Inst Pointer to a valid BPLib_Instance_t
 *  \param[in] ContId Contact ID
 *  \param[in] Bundle Pointer to bundle to ingress
 *  \param[in] Size Size of the bundle to ingress
 *  \param[in] Timeout Time for pending on CL
 *
 *  \return Execution status
 *  \retval BPLIB_SUCCESS when BPLib_CLA_Ingress was successful
 */
BPLib_Status_t BPLib_CLA_Ingress(BPLib_Instance_t* Inst, uint32_t ContId,
                                    const void *Bundle, size_t Size, uint32_t Timeout);

/**
 * \brief CLA Egress function
 *
 *  \par Description
 *       Receive bundle from Bundle Interface and send it to CL
 *
 *  \par Assumptions, External Events, and Notes:
 *       None
 *
 *  \param[in] Inst Pointer to a valid BPLib_Instance_t
 *  \param[in] ContId Contact ID
 *  \param[in] BundleOut Pointer to put egressing bundle into
 *  \param[in] Size Size of the received bundle to return
 *  \param[in] BufLen Length of the buffer provided (the bundle pointer)
 *  \param[in] Timeout Time to pend on contact egress queue (in milliseconds)
 *
 *  \return Execution status
 *  \retval BPLIB_SUCCESS when BPLib_CLA_Egress was successful
 */
BPLib_Status_t BPLib_CLA_Egress(BPLib_Instance_t* Inst, uint32_t ContId, void *BundleOut,
                                size_t *Size, size_t BufLen, uint32_t Timeout);

/** Transport-aware dequeue. Report every successful call exactly once with
 * EgressComplete after sending, including local encoding or socket errors.
 * The legacy Egress API treats successful buffer handoff as completion. */
BPLib_Status_t BPLib_CLA_EgressBegin(BPLib_Instance_t *Inst, uint32_t ContId, void *BundleOut,
                                    size_t *Size, size_t BufLen, uint32_t Timeout, int64_t *Ticket);

/** Complete a queue attempt, never a custody transfer. Sent means a successful
 * send including the final transfer ACK for TCPCLv4. A zero ticket is a no-op. */
BPLib_Status_t BPLib_CLA_EgressComplete(BPLib_Instance_t *Inst, int64_t Ticket, bool Sent);

/**
 * \brief Validate Contacts Configuration
 *
 *  \par Description
 *       Validate configuration parameters
 *
 *  \par Assumptions, External Events, and Notes:
 *       - This function is called by whatever external task handles table management.
 *         Every time a new Contacts Configuration is loaded, this function should be called to
 *         validate its parameters.
 *
 *  \param[in] TblData Pointer to the config table
 *
 *  \return Execution status
 *  \retval BPLIB_SUCCESS Validation was successful
 */
BPLib_Status_t BPLib_CLA_ContactsTblValidateFunc(void *TblData);

/**
 * \brief     Find the requested contact ID in the Contacts Configuration and pass that information to the
 *            CLA proxy to configure the CLA with
 * \param[in] Inst Pointer to bplib instance
 * \param[in] ContactId (uint32_t) Contact ID from the Contacts Configuration to setup
 * \return    Execution status
 * \retval    BPLIB_SUCCESS: Successful execution
 * \retval    BPLIB_CLA_UNKNOWN_CONTACT: Contact ID could not be found in the Contacts Configuration
 * \retval    BPLIB_CLA_CONTACTS_MAX_REACHED: Setting up contact would exceed maximum simultaneous
 *                                            contacts allowed
 */
BPLib_Status_t BPLib_CLA_ContactSetup(BPLib_Instance_t *Inst, uint32_t ContactId);

/**
 * \brief     Pass Contact ID to start, on to CLA proxy
 * \param[in] ContactId (uint32_t) Contact ID from the Contacts Configuration to start
 * \return    Execution status
 * \retval    BPLIB_SUCCESS: Successful execution
 * \retval    BPLIB_CLA_UNKNOWN_CONTACT: Provided contact ID does not match a contact ID in
 *                                       the Contacts Configuration
 * \retval    BPLIB_CLA_INCORRECT_STATE: CLA task not in the correct state for
 *                                       successful operation
 * \retval    BPLIB_INVALID_CONT_ID_ERR: Provided contact ID is invalid
 * \retval    BPLIB_CLA_IO_ERROR: A UDP conntection couldn't be set to running
 */
BPLib_Status_t BPLib_CLA_ContactStart(BPLib_Instance_t *Inst, uint32_t ContactId);

/**
 * \brief     Pass Contact ID to stop, on to CLA proxy
 * \param[in] Instance  Instance that hold CT context of all open CCSs
 * \param[in] ContactId Contact ID from the Contacts Configuration to stop
 * \return    Execution status
 * \retval    BPLIB_SUCCESS: Successful execution
 * \retval    BPLIB_CLA_UNKNOWN_CONTACT: Provided contact ID does not match a contact ID in
 *                                       the Contacts Configuration
 * \retval    BPLIB_CLA_INCORRECT_STATE: CLA task not in the correct state for
 *                                       successful operation
 * \retval    BPLIB_INVALID_CONT_ID_ERR: Provided contact ID is invalid
 */
BPLib_Status_t BPLib_CLA_ContactStop(BPLib_Instance_t* Instance, uint32_t ContactId);

/**
 * \brief     If the contact has been stopped, deconfigure the CLA via BI, CT, EBP, and CLA
 * \param[in] ContactId (uint32_t) Contact ID from the Contacts Configuration to teardown
 * \return    Execution status
 * \retval    BPLIB_SUCCESS: Successful execution
 * \retval    BPLIB_CLA_UNKNOWN_CONTACT: Provided contact ID does not match a contact ID in
 *                                       the Contacts Configuration
 * \retval    BPLIB_CLA_INCORRECT_STATE: CLA task not in the correct state for
 *                                       successful operation
 * \retval    BPLIB_INVALID_CONT_ID_ERR: Provided contact ID is invalid
 */
BPLib_Status_t BPLib_CLA_ContactTeardown(BPLib_Instance_t *Inst, uint32_t ContactId);

/**
  * \brief      Get access to the run state of a particular contact
  * \param[in]  ContactId (uint32_t) Contact ID from the Contacts Configuration of whose run
  *                                  state should be returned
  * \param[out] ReturnState (BPLib_CLA_ContactRunState_t*) If the contact ID is deemed valid,
  *                                                        this will be the state of the request
  *                                                        contact at the contact ID
  * \return     Execution Status
  * \retval     BPLIB_SUCCESS: Successful execution
  * \retval     BPLIB_INVALID_CONT_ID_ERR: Provided contact ID is invalid
  */
BPLib_Status_t BPLib_CLA_GetContactRunState(uint32_t ContactId, BPLib_CLA_ContactRunState_t* ReturnState);

/**
  * \brief     Set the run state of the provided contact
  * \param[in] ContactId (uint32_t) Contact ID from the Contacts Configuration whose run state is being requested to change
  * \param[in] RunState  (BPLib_CLA_ContactRunState_t) Requested run state of the provided contact ID from the Contacts Configuration
  * \return    Execution status
  * \retval    BPLIB_SUCCESS: Successfully changed the run state of the provided contact ID to the provided run state
  * \retval    BPLIB_INVALID_CONT_ID_ERR: Provided contact ID does not match a contact ID in the Contacts Configuration
  */
 BPLib_Status_t BPLib_CLA_SetContactRunState(uint32_t ContactId, BPLib_CLA_ContactRunState_t RunState);

#endif /* BPLIB_CLA_H */
