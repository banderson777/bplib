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

/*******************************************************************************
** FlushPending Tests
*/
void Test_BPLib_STOR_FlushPending_NullParams(void)
{
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(NULL), BPLIB_NULL_PTR_ERROR);
}

void Test_BPLib_STOR_FlushPending_NoBundles(void)
{
    BplibInst.BundleStorage.InsertBatchSize = 0;

    /* Flush to disk */
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst), BPLIB_SUCCESS);
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);

    /* Ensure no events */
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);
}

void Test_BPLib_STOR_FlushPending_Nominal(void)
{
    BPLib_Bundle_t Bundle;
    BPLib_STOR_Test_CreateTestBundle(&Bundle, 0);

    /* Place bundle in storage batch */
    BplibInst.BundleStorage.InsertBatch[0] = &Bundle;
    BplibInst.BundleStorage.InsertBatchSize = 1;

    /* Flush to disk */
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst), BPLIB_SUCCESS);
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);

    /* Ensure the bundle was freed from memory after being stored */
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, 1);

    /* Ensure no events */
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);

    /* Ensure batch size was reset */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, 0);

    /* Free the test bundle (for most test cases this is done in utils.c) */
    BPLib_STOR_Test_FreeTestBundle(&Bundle);
}

void Test_BPLib_STOR_FlushPending_SQLFail(void)
{
    BPLib_Bundle_t Bundle;

    Bundle.Meta.IsCustodial = false;

    /* Place bundle in storage batch */
    BplibInst.BundleStorage.InsertBatch[0] = &Bundle;
    BplibInst.BundleStorage.InsertBatchSize = 1;

    /* Break the SQL layer by setting the sql instance to null */
    BplibInst.BundleStorage.db = NULL;
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst), BPLIB_STOR_SQL_STORAGE_ERR);

    /* Ensure the bundle was still freed despite the SQL error */
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, 1);

    /* Look for event message */
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 1);
    UtAssert_INT32_EQ(context_BPLib_EM_SendEvent[0].EventID, BPLIB_STOR_SQL_STORE_ERR_EID);
}

/*******************************************************************************
** StoreBundle Tests
*/

/* Test StoreBundle Guards against Null Params */
void Test_BPLib_STOR_StoreBundle_NullParams(void)
{
    BPLib_Bundle_t Bundle;

    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(NULL, &Bundle), BPLIB_NULL_PTR_ERROR);
    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, NULL), BPLIB_NULL_PTR_ERROR);
}

/* With host grouping enabled these noncustodial fixtures must commit
 * immediately even when the compiled array holds many records. */
static size_t NoncustodialLimit(void)
{
    return BplibInst.BundleStorage.LocalGroup ? 1 : BPLIB_STOR_INSERTBATCHSIZE;
}

/* Test StoreBundle succeeds for valid bundle */
void Test_BPLib_STOR_StoreBundle_Nominal(void)
{
    BPLib_Bundle_t Bundle;
    BPLib_STOR_Test_CreateTestBundle(&Bundle, 0);

    Bundle.Meta.IsCustodial = false;
    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, &Bundle), BPLIB_SUCCESS);

    /* The lab commits a single bundle immediately. Larger batches keep it
     * pending until FlushPending, with the same final ownership contract. */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, NoncustodialLimit() > 1);

    /* Flush to disk */
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst), BPLIB_SUCCESS);
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);

    /* Ensure the bundle was freed from memory after being stored */
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, 1);

    /* Ensure batch size was reset */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, 0);

    /* Free the test bundle (for most test cases this is done in utils.c) */
    BPLib_STOR_Test_FreeTestBundle(&Bundle);
}

/* Test StoreBundle frees bundles if SQL fails. Note: because there are no SQL
** stubs, the only way I could force this to fail is by setting the db to NULL,
** which triggers some error logic in SQL implementation
*/
void Test_BPLib_STOR_StoreBundle_SQLFail(void)
{
    BPLib_Bundle_t Bundle;

    BPLib_STOR_Test_CreateTestBundle(&Bundle, 0);

    Bundle.Meta.IsCustodial = false;
    
    /* The API that triggers the SQL transaction must surface its failure. */
    sqlite3 *saved_db = BplibInst.BundleStorage.db;
    BplibInst.BundleStorage.db = NULL;
    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, &Bundle),
                      NoncustodialLimit() == 1 ? BPLIB_STOR_SQL_STORAGE_ERR : BPLIB_SUCCESS);
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst),
                      NoncustodialLimit() == 1 ? BPLIB_SUCCESS : BPLIB_STOR_SQL_STORAGE_ERR);
    BplibInst.BundleStorage.db = saved_db;
    BPLib_STOR_Test_FreeTestBundle(&Bundle);

    /* Ensure the bundle was still freed despite the SQL error */
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, 1);

    /* Look for event message */
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 1);
    UtAssert_INT32_EQ(context_BPLib_EM_SendEvent[0].EventID, BPLIB_STOR_SQL_STORE_ERR_EID);

    /* Ensure batch size was reset */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, 0);
}

/* Test that storing a batch worth of bundles places the bundles in persistent storage */
void Test_BPLib_STOR_StoreBundle_StoreBatch(void)
{
    BPLib_Bundle_t Bundles[BPLIB_STOR_INSERTBATCHSIZE];
    int i;

    /* Store a batch worth of bundles */
    for (i = 0; i < BPLIB_STOR_INSERTBATCHSIZE - 1; i++)
    {
        BPLib_STOR_Test_CreateTestBundle(&Bundles[i], i);
        Bundles[i].blocks.PrimaryBlock.Timestamp.CreateTime = i;
        Bundles[i].Meta.IsCustodial = false;
        UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, &Bundles[i]), BPLIB_SUCCESS);
    }

    /* The final insert leaves no pending data in either profile. */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, NoncustodialLimit() - 1);

    /* Store the bundle that triggers the batch */
    BPLib_STOR_Test_CreateTestBundle(&Bundles[BPLIB_STOR_INSERTBATCHSIZE - 1], 0);
    Bundles[i].blocks.PrimaryBlock.Timestamp.CreateTime = BPLIB_STOR_INSERTBATCHSIZE - 1;
    Bundles[i].blocks.PrimaryBlock.BundleId = BPLIB_STOR_INSERTBATCHSIZE - 1; /* To prevent duplicates */
    Bundles[i].Meta.IsCustodial = false;
    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, &Bundles[i]), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, 0);

    /* No events */
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);

    /* Ensure the bundle was freed from memory after being stored */
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, BPLIB_STOR_INSERTBATCHSIZE);

    /* Ensure batch size was reset */
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, 0);

    /* Free the test bundles (for most test cases this is done in utils.c) */
    for (i = 0; i < BPLIB_STOR_INSERTBATCHSIZE; i++)
    {
        BPLib_STOR_Test_FreeTestBundle(&Bundles[i]);
    }
}

/* Test that storing a batch worth of duplicate bundles only stores one bundle */
void Test_BPLib_STOR_StoreBundle_Duplicates(void)
{
    BPLib_Bundle_t first, replay;

    /* A retransmission has the same identity and bytes but owns a distinct
     * allocation. Commit the original before replay for every batch size. */
    BPLib_STOR_Test_CreateTestBundle(&first, 0);
    BPLib_STOR_Test_CreateTestBundle(&replay, 0);
    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, &first), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst), BPLIB_SUCCESS);
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 0);
    UtAssert_INT32_EQ(BPLib_STOR_StoreBundle(&BplibInst, &replay), BPLIB_SUCCESS);
    UtAssert_INT32_EQ(BPLib_STOR_FlushPending(&BplibInst), BPLIB_SUCCESS);
    UtAssert_STUB_COUNT(BPLib_EM_SendEvent, 1);
    UtAssert_INT32_EQ(context_BPLib_EM_SendEvent[0].EventID, BPLIB_STOR_DUPL_DBG_EID);
    UtAssert_STRINGBUF_EQ("Ignored %ld duplicate bundles in store batch.", BPLIB_EM_EXPANDED_EVENT_SIZE,
                           context_BPLib_EM_SendEvent[0].Spec, BPLIB_EM_EXPANDED_EVENT_SIZE);
    UtAssert_INT32_EQ(BplibInst.BundleStorage.BundleCountStored, 1);
    UtAssert_INT32_EQ(BplibInst.BundleStorage.InsertBatchSize, 0);
    UtAssert_STUB_COUNT(BPLib_MEM_BundleFree, 2);
    BPLib_STOR_Test_FreeTestBundle(&first);
    BPLib_STOR_Test_FreeTestBundle(&replay);
}

void Test_BPLib_SQL_StoreMetadata_ValidCreateTimeValidDtnTime(void)
{
    /* 
    ** BPLib_SQL_StoreMetadata() needs the SQL DB set up before its operations can
    ** be carried out. This means going through the higher level function
    ** BPLib_STOR_StoreBundle()
    */

    BPLib_Bundle_t Bundle;
    uint64_t       CurrDtnTime;
    int64_t        MonoTime;
    BPLib_Status_t Status;

    /* Initialize values needed for testing */
    BPLib_STOR_Test_CreateTestBundle(&Bundle, 0);
    CurrDtnTime                             = Bundle.blocks.PrimaryBlock.Timestamp.CreateTime;
    MonoTime                                = 0;
    BplibInst.BundleStorage.InsertBatchSize = 1;
    BplibInst.BundleStorage.InsertBatch[0]  = &Bundle;

    /* Feed values to functions that will determine expiration time */
    UT_SetDeferredRetcode(UT_KEY(BPLib_TIME_GetCurrentDtnTime), 1, CurrDtnTime);
    UT_SetDeferredRetcode(UT_KEY(BPLib_TIME_GetCurrentDtnTime), 1, CurrDtnTime);
    UT_SetDeferredRetcode(UT_KEY(BPLib_TIME_GetMonotonicTime), 1, MonoTime);

    /* Run the function under test */
    Status = BPLib_STOR_FlushPending(&BplibInst);

    /* Show that the function was run successfully */
    UtAssert_EQ(BPLib_Status_t, Status, BPLIB_SUCCESS);

    /* Show that the correct branch was tested */
    UtAssert_STUB_COUNT(BPLib_TIME_GetCurrentDtnTime, 2);
    /* Only expiration reads the monotonic clock. Custody starts timing on send. */
    UtAssert_STUB_COUNT(BPLib_TIME_GetMonotonicTime, 1);

    /* Free memory used for bundle */
    BPLib_STOR_Test_FreeTestBundle(&Bundle);
}

void Test_BPLib_SQL_StoreMetadata_ValidCreateTimeInvalidDtnTime(void)
{
    /* 
    ** BPLib_SQL_StoreMetadata() needs the SQL DB set up before its operations can
    ** be carried out. This means going through the higher level function
    ** BPLib_STOR_StoreBundle()
    */
   
    BPLib_Bundle_t Bundle;
    BPLib_Status_t Status;

    /* Initialize values needed for testing */
    BPLib_STOR_Test_CreateTestBundle(&Bundle, 0);
    BplibInst.BundleStorage.InsertBatchSize = 1;
    BplibInst.BundleStorage.InsertBatch[0]  = &Bundle;

    /* Feed values to functions that will determine expiration time */
    UT_SetDeferredRetcode(UT_KEY(BPLib_TIME_GetCurrentDtnTime), 1, 0);

    /* Run the function under test */
    Status = BPLib_STOR_FlushPending(&BplibInst);

    /* Show that the function was run successfully */
    UtAssert_EQ(BPLib_Status_t, Status, BPLIB_SUCCESS);

    /* Show that the correct branch was tested */
    UtAssert_STUB_COUNT(BPLib_TIME_GetCurrentDtnTime, 1);
    UtAssert_STUB_COUNT(BPLib_TIME_GetMonotonicTime, 0);

    /* Free memory used for bundle */
    BPLib_STOR_Test_FreeTestBundle(&Bundle);
}

void Test_BPLib_SQL_StoreMetadata_InvalidCreateTime(void)
{
    BPLib_Bundle_t Bundle;
    BPLib_Status_t Status;

    /* Initialize values needed for testing */
    BPLib_STOR_Test_CreateTestBundle(&Bundle, 0);
    Bundle.blocks.PrimaryBlock.Timestamp.CreateTime = 0;
    BplibInst.BundleStorage.InsertBatchSize         = 1;
    BplibInst.BundleStorage.InsertBatch[0]          = &Bundle;
    
    /* Initialize the age block */
    Bundle.blocks.ExtBlocks[0].Header.BlockType           = BPLib_BlockType_Age;
    Bundle.blocks.ExtBlocks[0].BlockData.AgeBlockData.Age = 1000;

    /* Run the function under test */
    Status = BPLib_STOR_FlushPending(&BplibInst);

    /* Show that the function was run successfully */
    UtAssert_EQ(BPLib_Status_t, Status, BPLIB_SUCCESS);

    /* Show that the correct branch was tested */
    UtAssert_STUB_COUNT(BPLib_TIME_GetCurrentDtnTime, 0);
    UtAssert_STUB_COUNT(BPLib_TIME_GetMonotonicTime, 0);

    /* Free memory used for bundle */
    BPLib_STOR_Test_FreeTestBundle(&Bundle);
}

void TestBplib_STOR_Store_Register(void)
{
    ADD_TEST(Test_BPLib_STOR_FlushPending_NullParams);
    ADD_TEST(Test_BPLib_STOR_FlushPending_NoBundles);
    ADD_TEST(Test_BPLib_STOR_FlushPending_Nominal);
    ADD_TEST(Test_BPLib_STOR_FlushPending_SQLFail);
    ADD_TEST(Test_BPLib_STOR_StoreBundle_NullParams);
    ADD_TEST(Test_BPLib_STOR_StoreBundle_Nominal);
    ADD_TEST(Test_BPLib_STOR_StoreBundle_SQLFail);
    ADD_TEST(Test_BPLib_STOR_StoreBundle_StoreBatch);
#if BPLIB_ALLOW_DUPLICATE_BUNDLES == false
    ADD_TEST(Test_BPLib_STOR_StoreBundle_Duplicates);
#endif
    ADD_TEST(Test_BPLib_SQL_StoreMetadata_ValidCreateTimeValidDtnTime);
    ADD_TEST(Test_BPLib_SQL_StoreMetadata_ValidCreateTimeInvalidDtnTime);
    ADD_TEST(Test_BPLib_SQL_StoreMetadata_InvalidCreateTime);
}
