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

/*
 * Include
 */
#include "bplib_stor_test_utils.h"
#include "bplib_nc.h"

/*******************************************************************************
** EgressForID Tests
*/

/* Test STOR_EgressForID guards against Null Params and Bad Params */
void Test_BPLib_STOR_EgressForID_NullParams(void)
{
    size_t NumEgressed;

    /* Null Params */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(NULL, 0, true, &NumEgressed), BPLIB_NULL_PTR_ERROR);
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, 0, true, NULL), BPLIB_NULL_PTR_ERROR);

    /* Bad MAX_CHANNELS and MAX_CONTACTS Value */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, BPLIB_MAX_NUM_CHANNELS + 1, true, &NumEgressed), BPLIB_STOR_PARAM_ERR);
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, BPLIB_MAX_NUM_CONTACTS + 1, false, &NumEgressed), BPLIB_STOR_PARAM_ERR);
}

/* Test STOR_EgressForID Nominal Contact Behavior */
void Test_BPLib_STOR_EgressForID_NominalChan(void)
{
    size_t NumEgressed = 0;
    BPLib_Bundle_t *LoadedBundle;
    uint32_t EgressID = 0;

    /** Step 1: Load all available bundles into an egress batch **/

    /* Select a filter for the DestEID range matching the test bundle */
    BplibInst.ChanCtxt[EgressID].Config.LocalServiceNumber = 1;
    
    /* One wake selects, enqueues and marks the batch. */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, EgressID, true, &NumEgressed), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(NumEgressed, 1);

    /* Ensure bundle egressed to channel */
    UtAssert_STUB_COUNT(BPLib_QM_WaitQueueTryPush, 1);

    /* Check Bundle Contents */
    LoadedBundle = Context_BPLib_QM_WaitQueueTryPush[0].Bundle;
    UtAssert_NOT_NULL(LoadedBundle);
    UtAssert_INT32_EQ(LoadedBundle->Meta.EgressID, EgressID);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.Timestamp.CreateTime, 797186475264);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.Lifetime, 5000);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.DestEID.Node, 100);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.DestEID.Service, 1);

    /* Check blob contents */
    UtAssert_StrCmp((char*)LoadedBundle->blob->user_data.BigData, "CBOR Blob", "Blob Comparison: %s == %s",
        (char*)LoadedBundle->blob->user_data.BigData, "CBOR Blob");

    UtAssert_INT32_EQ(BplibInst.BundleStorage.ChannelLoadBatches[EgressID].Size, 0);
    /* A second wake must not enqueue the same row. */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, EgressID, true, &NumEgressed), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(NumEgressed, 0);
    /* This check ensures LoadBatch_Reset was called */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.ChannelLoadBatches[EgressID].Size, 0);
}

/* Test STOR_EgressForID Nominal Contact Behavior */
void Test_BPLib_STOR_EgressForID_NominalCont(void)
{
    size_t NumEgressed = 0;
    BPLib_Bundle_t *LoadedBundle;
    uint32_t EgressID = 0;

    /** Step 1: Load all available bundles into an egress batch **/

    /* Select a filter for the DestEID range matching the test bundle */
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MaxNode = 100;
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MinNode = 100;
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MaxService = 1;
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MinService = 1;
    
    /* One wake selects, enqueues and marks the batch. */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, EgressID, false, &NumEgressed), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(NumEgressed, 1);

    /* Ensure bundle egressed to channel */
    UtAssert_STUB_COUNT(BPLib_QM_WaitQueueTryPush, 1);

    /* Check Bundle Contents */
    LoadedBundle = Context_BPLib_QM_WaitQueueTryPush[0].Bundle;
    UtAssert_NOT_NULL(LoadedBundle);
    UtAssert_INT32_EQ(LoadedBundle->Meta.EgressID, EgressID);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.Timestamp.CreateTime, 797186475264);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.Lifetime, 5000);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.DestEID.Node, 100);
    UtAssert_UINT32_EQ(LoadedBundle->blocks.PrimaryBlock.DestEID.Service, 1);

    /* Check blob contents */
    UtAssert_StrCmp((char*)LoadedBundle->blob->user_data.BigData, "CBOR Blob", "Blob Comparison: %s == %s",
        (char*)LoadedBundle->blob->user_data.BigData, "CBOR Blob");

    UtAssert_INT32_EQ(BplibInst.BundleStorage.ContactLoadBatches[EgressID].Size, 0);
    /* A second wake must not enqueue the same row. */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, EgressID, false, &NumEgressed), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(NumEgressed, 0);
    /* This check ensures LoadBatch_Reset was called */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.ChannelLoadBatches[EgressID].Size, 0);
}

/* Test STOR_EgressForID frees Bundles if the bundle can't be pushed */
void Test_BPLib_STOR_EgressForID_WaitQueuePushFail(void)
{
    size_t NumEgressed = 0;
    uint32_t EgressID = 0;

    UT_SetDefaultReturnValue(UT_KEY(BPLib_QM_WaitQueueTryPush), (UT_IntReturn_t) false);

    /** Step 1: Load all available bundles into an egress batch **/

    /* Select a filter for the DestEID range matching the test bundle */
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MaxNode = 100;
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MinNode = 100;
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MaxService = 1;
    BplibInst.ContCtxt[EgressID].Config.DestEIDs[0].MinService = 1;
    
    /* Rejected queue pushes leave the same row unread for the next wake. */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, EgressID, false, &NumEgressed), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(NumEgressed, 0);
    UtAssert_STUB_COUNT(BPLib_QM_WaitQueueTryPush, 1);
    UtAssert_INT32_EQ(BplibInst.BundleStorage.ContactLoadBatches[EgressID].Size, 1);
    UtAssert_INT32_EQ(BplibInst.BundleStorage.ContactLoadBatches[EgressID].ReadIndex, 0);
    /* Verify bundlefree was called (Why this is 2: The test fixture calls Free once during store()) */
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, 1 + 1);
}

/* Test that one bundle without an available contact path does not get egressed */
void Test_BPLib_STOR_EgressForID_NoBundles(void)
{
    size_t NumEgressed = 0;
    uint32_t InvalidServ = 3;
    uint32_t EgressID = 0;

    /** Step 1: Load all available bundles into an egress batch **/

    /* Select a filter for the DestEID range matching the test bundle */
    BPLib_NC_ConfigPtrs.ChanConfigPtr->Configs[EgressID].LocalServiceNumber = 100;
    BPLib_NC_ConfigPtrs.ChanConfigPtr->Configs[EgressID].LocalServiceNumber = InvalidServ;
    
    /* Verify Egress Success and Egress Count remains 0 */
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, EgressID, true, &NumEgressed), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(NumEgressed, 0);
    UtAssert_STUB_COUNT(BPLib_QM_WaitQueueTryPush, 0);

    /* Verify bundle is NOT in the batch */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.ContactLoadBatches[EgressID].Size, 0);
}

/* Test STOR_EgressForDestEid handles a SQL Failure */
void Test_BPLib_STOR_EgressForID_SQLFail(void)
{
    size_t NumEgressed;

    /* Force sql statements to fail by passing a NULL instance */
    BplibInst.BundleStorage.db = NULL;
    UtAssert_INT32_EQ(BPLib_STOR_EgressForID(&BplibInst, 0, true, &NumEgressed),
        BPLIB_STOR_SQL_LOAD_IDS_ERR);

    /* Look for event message */
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 1);
    UtAssert_INT32_EQ(context_BPLib_EM_SendEvent[0].EventID, BPLIB_STOR_SQL_LOAD_ERR_EID);
}

void TestBplib_STOR_Load_Register(void)
{
    /* Load (Egress) Tests */
     ADD_TEST_ONE_BUNDLE(Test_BPLib_STOR_EgressForID_NullParams);
     ADD_TEST_ONE_BUNDLE(Test_BPLib_STOR_EgressForID_NominalChan);
     ADD_TEST_ONE_BUNDLE(Test_BPLib_STOR_EgressForID_NominalCont);
     ADD_TEST_ONE_BUNDLE(Test_BPLib_STOR_EgressForID_WaitQueuePushFail);
     ADD_TEST_ONE_BUNDLE(Test_BPLib_STOR_EgressForID_NoBundles);
     ADD_TEST_ONE_BUNDLE(Test_BPLib_STOR_EgressForID_SQLFail);
}
