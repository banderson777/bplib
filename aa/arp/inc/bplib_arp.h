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

#ifndef BPLIB_ARP_H
#define BPLIB_ARP_H

/*
** Includes
*/

#include "bplib_api_types.h"
#include "bplib_cfg.h"
#include "bplib_eid.h"
#include "bplib_ct.h"


/*
** Macros
*/

// Only uncomment locally, shouldn't be included in the main branch
//#define BPLIB_ARP_DEBUG_PRINTS_ENABLED (1)


/* ======== */
/* Typedefs */
/* ======== */

/**
 * \brief CRS configuration member
 */
typedef struct
{
    BPLib_EID_t DestEID;
    uint32_t    TimeTrigger;
    uint32_t    SizeTrigger;
} BPLib_ARP_CRSSet_t;

/**
 * \brief CRS configuration
 */
typedef struct
{
    BPLib_ARP_CRSSet_t CRS_Set[BPLIB_MAX_NUM_CRS];
} BPLib_ARP_CRSTable_t;

/**
 * \brief Identifiers for standard administrative record ADUs that are used in
 *        providing some of the features of the Bundle Protocol
 */
typedef enum
{
    BPLib_CT_BsrRecordTypeCode = 1,
    /* BPLib_CT_???RecordTypeCode = 2, */
    BPLib_CT_CrsRecordTypeCode = 3, /* Legacy lab code. */
    BPLib_CT_StandardCrsRecordTypeCode = 14,
    BPLib_CT_CcsRecordTypeCode = 13,

    /* Others here when applicable */
} BPLib_ARP_AdminRecordTypeCode_t;

/**
 * \brief The various forms the contents of the Administrative Record can take
 */
typedef union
{
    /* BPLib_ARP_BundleStatusReport_t        BSR; */
    /* BPLib_ARP_CompressedReportingSignal_t CRS; */

    /**
     * \brief The value to the disposition key, bundle sequence collection value
     *        CBOR map that represents a CCS. The actual key (disposition code) is
     *        inside the BPLib_CT_BundleSeqCollection_t struct
     */
    BPLib_CT_DeserializedCcs_t CCS;

    /* Others when applicable */
} BPLib_ARP_AdminRecordBody_t;

/**
 * \brief Standard and typically small ADUs that are used in providing some of the
 *        features of the Bundle Protocol as a response to bundle transmission
 *        requests presented by nodes' application agents.
 */
struct BPLib_ARP_AdminRecord
{
    BPLib_ARP_AdminRecordTypeCode_t AdminRecordType; /** \brief Administrative record type */
    BPLib_ARP_AdminRecordBody_t     AdminRecordBody; /** \brief Contents of the admin record, dependent on type of admin record */
};

typedef struct 
{
    uint64_t SequenceNum;
} BPLib_ARP_Context_t;

/* =================== */
/* Function Prototypes */
/* =================== */

/**
 * \brief Admin Records Processor initialization
 *
 *  \par Description
 *       ARP initialization function
 *
 *  \par Assumptions, External Events, and Notes:
 *       None
 *
 *  \return Execution status
 *  \retval BPLIB_SUCCESS Initialization was successful
 */
int BPLib_ARP_Init(void);

/**
 * \brief Validate CRS Table Table configurations
 *
 *  \par Description
 *       Validate configuration table parameters
 *
 *  \par Assumptions, External Events, and Notes:
 *       - This function is called by whatever external task handles table management.
 *         Every time a new CRS table is loaded, this function should be called to
 *         validate its parameters.
 *
 *  \param[in] TblData Pointer to the config table
 *
 *  \return Execution status
 *  \retval BPLIB_SUCCESS Validation was successful
 * \retval    BPLIB_TABLE_OUT_OF_RANGE_ERR_CODE: table parameters are out of range
 */
BPLib_Status_t BPLib_ARP_CRSTblValidateFunc(void *TblData);

/**
 * \brief     Convert the disposition code into an index into a bundle sequence collection array
 * \note      This only works if disposition codes are contiguous
 * \details   In order to turn a semi-contiguous list of disposition codes into an
 *            index we just need to make the most negative number into 0. This
 *            doesn't take into account the fact that 0 is skipped though, so we
 *            must check if the number is positive and, if so, shift the value back
 *            by 1 to make the index contiguous.
 * \param[in] DispositionCode The dispoisition code of a custody signal
 * \return    Index into a Bundle Sequence Collection array that maps the
 *            disposition code value to the Bundle Sequence Collection associated
 *            with that disposition code
 */
BPLib_CT_SeqCollectionIdx_t BPLib_ARP_GetDispCodeIdx(BPLib_CT_DispositionCode_t DispositionCode);

/**
 * \brief      Count the Bundle Status Report then overwrite Bundle's user
 *             data with the administrative record provided
 * \param[in]  AdminRecord Decoded Bundle Status Report administrative record
 * \param[out] Bundle      Bundle whose user_data will be overwritten with
 *                         AdminRecord
 * \return    void
 */
void BPLib_ARP_ProcessBsr(BPLib_ARP_AdminRecord_t* AdminRecord, BPLib_Bundle_t* Bundle);

/**
 * \brief     Count the Compressed Reporting Signal then overwrite Bundle's user
 *            data with the administrative record provided
 * \param[in]  AdminRecord Decoded Compressed Reporting Signal administrative record
 * \param[out] Bundle      Bundle whose user_data will be overwritten with
 *                         AdminRecord
 * \return    void
 */
void BPLib_ARP_ProcessCrs(BPLib_ARP_AdminRecord_t* AdminRecord, BPLib_Bundle_t* Bundle);

/**
 * \brief      Count the Compressed Custody Signal then overwrite Bundle's user
 *             data with the administrative record provided
 * \param[in]  AdminRecord Decoded Compressed Custody Signal administrative record
 *
 * \return    void
 */
void BPLib_ARP_ProcessNewCcs(BPLib_ARP_AdminRecord_t* AdminRecord);

/**
 * \brief     When an open CCS hits a trigger, whether it be size, time, or number
 *            of open CCSs, this function will wrap that CCS into a bundle and
 *            place it on the job queue
 * \param[in] Instance      Abstraction of the node that will be used for putting
 *                          the bundle with a CCS in the payload on the job queue.
 *                          Instance also contains the memory pool used to create
 *                          the bundle
 * \param[in] InProgressCcs An in-progress CCS that has reached a configured limit
 * \return    BPLIB_SUCCESS once queued. On failure the caller retains the signal for retry.
 */
BPLib_Status_t BPLib_ARP_ProcessInProgressCcs(BPLib_Instance_t* Instance, BPLib_CT_OpenCcs_t* InProgressCcs);

#endif /* BPLIB_ARP_H */
