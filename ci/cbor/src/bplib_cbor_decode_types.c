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

#include "bplib_cbor_internal.h"
#include "bplib_eid.h"


/*******************************************************************************
* Exported Parsing Helpers
*/

BPLib_Status_t BPLib_QCBOR_EnterIndefiniteArray(QCBORDecodeContext* ctx, QCBORItem* ArrayItem)
{
    QCBORError QStatus;

    if ((ctx == NULL) || (ArrayItem == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    /* Ensure ctx is pointing to an array. */
    QCBORDecode_EnterArray(ctx, ArrayItem);
    QStatus = QCBORDecode_GetError(ctx);
    if (QStatus != QCBOR_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_ENTER_INDEF_ARRAY_ERR;
    }

    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_EnterDefiniteArray(QCBORDecodeContext* ctx, QCBORItem* ArrayItem)
{
    BPLib_Status_t Status;

    Status = BPLib_QCBOR_EnterIndefiniteArray(ctx, ArrayItem);
    if (Status != BPLIB_SUCCESS)
    {
        return Status;
    }

    /* Ensure the length isn't indicating this is an indefinite array
    ** Note: According QCBOR docs, UINT16_MAX is used to indicate indefinte length
    */
    if (ArrayItem->val.uCount > QCBOR_MAX_ITEMS_IN_ARRAY)
    {
        ArrayItem->val.uCount = 0;
        return BPLIB_CBOR_DEC_TYPES_ENTER_DEF_ARRAY_COUNT_ERR;
    }

    /* Now it is safe to conclude this is a definite array */
    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_ExitArray(QCBORDecodeContext* ctx)
{
    QCBORError QStatus;

    if (ctx == NULL)
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    QCBORDecode_ExitArray(ctx);
    QStatus = QCBORDecode_GetError(ctx);
    if (QStatus != QCBOR_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_EXIT_DEF_ARRAY_QCBOR_ERR;
    }

    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_EnterMap(QCBORDecodeContext* Context, QCBORItem* MapItem)
{
    QCBORError QStatus;

    if (Context == NULL)
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    /* Make sure the next item is a map */
    QCBORDecode_EnterMap(Context, MapItem);

    QStatus = QCBORDecode_GetError(Context);
    if (QStatus != QCBOR_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_ENTER_MAP_ERR;
    }

    /* Ensure that this is a definite map */
    if (MapItem->val.uCount > QCBOR_MAX_ITEMS_IN_ARRAY)
    {
        MapItem->val.uCount = 0;
        return BPLIB_CBOR_DEC_TYPES_ENTER_MAP_COUNT_ERR;
    }

    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_ExitMap(QCBORDecodeContext* Context)
{
    QCBORError QStatus;

    if (Context == NULL)
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    QCBORDecode_ExitMap(Context);

    QStatus = QCBORDecode_GetError(Context);
    if (QStatus != QCBOR_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_EXIT_MAP_ERR;
    }

    return BPLIB_SUCCESS;
}

/*******************************************************************************
* RFC-9171 Type Parsers (Implementation)
*/

BPLib_Status_t BPLib_QCBOR_UInt64ParserImpl(QCBORDecodeContext* ctx, uint64_t* parsed)
{
    QCBORError QStatus;

    if ((ctx == NULL) || (parsed == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    QCBORDecode_GetUInt64(ctx, parsed);
    QStatus = QCBORDecode_GetError(ctx);
    if (QStatus != QCBOR_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_GET_UINT64_QCBOR_ERR;
    }
    return BPLIB_SUCCESS;
}

/** Normalize the explicit allocator form to the packed RFC 9758 node number. */
static BPLib_Status_t ParseIpnSsp(QCBORDecodeContext *ctx, BPLib_EID_t *parsed)
{
    QCBORItem array;
    BPLib_Status_t status = BPLib_QCBOR_EnterDefiniteArray(ctx, &array);
    if (status != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_EID_SCHEME_NOT_IMPL_ERR;

    /* Let the normal field and array-exit checks diagnose short or extra fields. */
    const bool explicit_allocator = array.val.uCount == 3;
    uint64_t allocator = 0;
    uint64_t node;
    if (explicit_allocator &&
        (BPLib_QCBOR_UInt64ParserImpl(ctx, &allocator) != BPLIB_SUCCESS || allocator > UINT32_MAX))
        return BPLIB_CBOR_DEC_TYPES_EID_IPN_NODE_DEC_ERR;
    if (BPLib_QCBOR_UInt64ParserImpl(ctx, &node) != BPLIB_SUCCESS ||
        (explicit_allocator && node > UINT32_MAX))
        return BPLIB_CBOR_DEC_TYPES_EID_IPN_NODE_DEC_ERR;
    if (BPLib_QCBOR_UInt64ParserImpl(ctx, &parsed->Service) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_EID_IPN_SERV_DEC_ERR;
    if (BPLib_QCBOR_ExitArray(ctx) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_EID_EXIT_SSP_ARRAY_ERR;
    if (array.val.uCount != 2 && array.val.uCount != 3)
        return BPLIB_CBOR_DEC_TYPES_EID_EXIT_SSP_ARRAY_ERR;

    parsed->IpnSspFormat = BPLIB_EID_IPN_SSP_FORMAT_TWO_DIGIT;
    parsed->Allocator = 0;
    parsed->Node = (allocator << 32) | node;
    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_EidDtnNoneParserImpl(QCBORDecodeContext* ctx, BPLib_EID_t* parsed)
{
    BPLib_Status_t Status;
    QCBORItem      ArrayItem;

    if ((ctx == NULL) || (parsed == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    /* Enter EID Array */
    Status = BPLib_QCBOR_EnterDefiniteArray(ctx, &ArrayItem);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_EID_ENTER_OUTER_ARRAY_ERR;
    }

    /* Parse URI Type: Note only IPN accepted */
    Status = BPLib_QCBOR_UInt64ParserImpl(ctx, &parsed->Scheme);
    if (Status != BPLIB_SUCCESS)
    {
        return Status;
    }
    if (parsed->Scheme != BPLIB_EID_SCHEME_IPN)
    {
        return BPLIB_CBOR_DEC_TYPES_EID_SCHEME_NOT_IMPL_ERR;
    }
    Status = ParseIpnSsp(ctx, parsed);
    if (Status != BPLIB_SUCCESS)
    {
        return Status;
    }

    /* Exit EID Array */
    Status = BPLib_QCBOR_ExitArray(ctx);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_EID_EXIT_OUTER_ARRAY_ERR;
    }

    return BPLIB_SUCCESS;
}


BPLib_Status_t BPLib_QCBOR_ReportToEidParserImpl(QCBORDecodeContext* ctx, BPLib_EID_t* parsed)
{
    BPLib_Status_t Status;
    QCBORItem      ArrayItem;

    if ((ctx == NULL) || (parsed == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    /* Enter EID Array */
    Status = BPLib_QCBOR_EnterDefiniteArray(ctx, &ArrayItem);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_EID_ENTER_OUTER_ARRAY_ERR;
    }

    /* Parse URI Type: Note only IPN accepted */
    Status = BPLib_QCBOR_UInt64ParserImpl(ctx, &parsed->Scheme);
    if (Status != BPLIB_SUCCESS)
    {
        return Status;
    }
    if (parsed->Scheme == BPLIB_EID_SCHEME_IPN)
    {
        Status = ParseIpnSsp(ctx, parsed);
        if (Status != BPLIB_SUCCESS)
        {
            return Status;
        }
    }
    else if (parsed->Scheme == BPLIB_EID_SCHEME_DTN)
    {
        Status = BPLib_QCBOR_UInt64ParserImpl(ctx, &parsed->Node);
        if (Status != BPLIB_SUCCESS)
        {
            return BPLIB_CBOR_DEC_TYPES_EID_DTN_ERR;
        }

        /* Only dtn:none EID allowed for DTN scheme */
        if (parsed->Node != 0)
        {
            return BPLIB_CBOR_DEC_TYPES_EID_DTN_ERR;
        }

        /* Set EID to DTN None */
        BPLib_EID_CopyEids(parsed, BPLIB_EID_DTN_NONE);
    }
    else
    {
        return BPLIB_CBOR_DEC_TYPES_EID_SCHEME_NOT_IMPL_ERR;
    }

    /* Exit EID Array */
    Status = BPLib_QCBOR_ExitArray(ctx);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_EID_EXIT_OUTER_ARRAY_ERR;
    }

    return BPLIB_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_TimestampParserImpl(QCBORDecodeContext* ctx, BPLib_CreationTimeStamp_t* parsed)
{
    BPLib_Status_t Status;
    QCBORItem      ArrayItem;

    if ((ctx == NULL) || (parsed == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    /* Enter Timestamp Array */
    Status = BPLib_QCBOR_EnterDefiniteArray(ctx, &ArrayItem);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_TIMESTAMP_ENTER_ARRAY_ERR;
    }

    /* First Element of the array should be creation timestamp */
    Status = BPLib_QCBOR_UInt64ParserImpl(ctx, &parsed->CreateTime);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_TIMESTAMP_CREATE_DEC_ERR;
    }

    /* Second Element of the array should be creation timestamp */
    Status = BPLib_QCBOR_UInt64ParserImpl(ctx, &parsed->SequenceNumber);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_TIMESTAMP_SEQ_NUM_DEC_ERR;
    }

    /* Exit timestamp Array */
    Status = BPLib_QCBOR_ExitArray(ctx);
    if (Status != BPLIB_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_TIMESTAMP_EXIT_ARRAY_ERR;
    }

    return QCBOR_SUCCESS;
}

BPLib_Status_t BPLib_QCBOR_CRCParserImpl(QCBORDecodeContext* ctx, uint64_t* parsed, uint64_t crc_type)
{
    UsefulBufC TemporaryByteStringBuffer;
    QCBORError QStatus;

    if ((ctx == NULL) || (parsed == NULL))
    {
        return BPLIB_NULL_PTR_ERROR;
    }

    if (crc_type == BPLib_CRC_Type_None)
    {
        /* if the CRC is of type "none", assume there is no CRC and skip further decoding */
        *parsed = 0;
        return BPLIB_SUCCESS;
    }

    /* get the CRC as a byte string */
    QCBORDecode_GetByteString(ctx, &TemporaryByteStringBuffer);
    QStatus = QCBORDecode_GetError(ctx);
    if (QStatus != QCBOR_SUCCESS)
    {
        return BPLIB_CBOR_DEC_TYPES_CRC_ENTER_BYTE_STR_ERR;
    }

    if (crc_type == BPLib_CRC_Type_CRC16)
    {
        if (TemporaryByteStringBuffer.len != 2)
        {
            return BPLIB_CBOR_DEC_TYPES_CRC_16_LEN_ERR;
        }
        else
        {
            /* unpack the network-byte-ordered 16-bit value, storing into the 64-bit destination */
            *parsed  = (uint64_t) ((uint8_t*)TemporaryByteStringBuffer.ptr)[0] <<  8u;
            *parsed |= (uint64_t) ((uint8_t*)TemporaryByteStringBuffer.ptr)[1];
            return BPLIB_SUCCESS;
        }

    }
    else if (crc_type == BPLib_CRC_Type_CRC32C)
    {
        if (TemporaryByteStringBuffer.len != 4)
        {
            return BPLIB_CBOR_DEC_TYPES_CRC_32_LEN_ERR;
        }
        else
        {
            /* unpack the network-byte-ordered 32-bit value, storing into the 64-bit destination */
            *parsed  = (uint64_t) ((uint8_t*)TemporaryByteStringBuffer.ptr)[0] << 24u;
            *parsed |= (uint64_t) ((uint8_t*)TemporaryByteStringBuffer.ptr)[1] << 16u;
            *parsed |= (uint64_t) ((uint8_t*)TemporaryByteStringBuffer.ptr)[2] <<  8u;
            *parsed |= (uint64_t) ((uint8_t*)TemporaryByteStringBuffer.ptr)[3];
            return BPLIB_SUCCESS;
        }
    }
    else
    {
        return BPLIB_CBOR_DEC_TYPES_CRC_UNSUPPORTED_TYPE_ERR;
    }
}

BPLib_Status_t BPLib_QCBOR_AdminRecordContentParserImpl(QCBORDecodeContext* ctx, BPLib_ARP_AdminRecord_t* Parsed)
{
    BPLib_Status_t Status = BPLIB_SUCCESS;

    /* NOTE: The admin record array entering and exiting is handled in BPLib_CBOR_DecodeCanonical() */

    if ((ctx == NULL) || (Parsed == NULL))
    {
        Status = BPLIB_NULL_PTR_ERROR;
    }

    if (Status == BPLIB_SUCCESS)
    {
        switch (Parsed->AdminRecordType)
        {
            case BPLib_CT_BsrRecordTypeCode:
                /* TODO: Parse BSR admin record contents */
                break;

            case BPLib_CT_StandardCrsRecordTypeCode:
            case BPLib_CT_CrsRecordTypeCode:
                /* TODO: Parse CRS admin record contents */
                break;

            case BPLib_CT_CcsRecordTypeCode:
                Status = BPLib_QCBOR_BundleSeqCollectionParserImpl(ctx, Parsed->AdminRecordBody.CCS.BundleSeqCollections, &(Parsed->AdminRecordBody.CCS.NumBundleSeqCollections));
                break;

            default:
                Status = BPLIB_CBOR_DEC_TYPES_ADMIN_REC_INV_REC_TYPE;
                break;
        }
    }

    return Status;
}

/** Parse a scoped or numeric sequence after entering its array. An EID
 * never aliases a locally allocated, nonzero numeric BSID. */
static BPLib_Status_t DecodeCcsSequence(QCBORDecodeContext *ctx,
                                         BPLib_CT_BundleSeqCollection_t *entry)
{
    QCBORItem item;
    uint64_t span = 0;

    if (QCBORDecode_PeekNext(ctx, &item) != QCBOR_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_ID_ERR;
    if (item.uDataType == QCBOR_TYPE_ARRAY)
    {
        if (entry->Legacy || BPLib_QCBOR_EidDtnNoneParserImpl(ctx, &entry->Destination) != BPLIB_SUCCESS ||
            !entry->Destination.Node) return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_ID_ERR;
    }
    else if (BPLib_QCBOR_UInt64ParserImpl(ctx, &entry->SeqId) != BPLIB_SUCCESS || entry->SeqId == 0)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_ID_ERR;
    if (BPLib_QCBOR_UInt64ParserImpl(ctx, &entry->FirstSeqNum) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_NUM_ERR;

    /* A contiguous run can be a single integer. Otherwise runs alternate
     * included and excluded positions, starting and ending with inclusion. */
    if (QCBORDecode_PeekNext(ctx, &item) != QCBOR_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_ENTER_ERR;
    bool array = item.uDataType == QCBOR_TYPE_ARRAY;
    if (array && BPLib_QCBOR_EnterDefiniteArray(ctx, &item) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_ENTER_ERR;
    entry->SeqRangeLen = array ? item.val.uCount : 1;
    if (entry->SeqRangeLen > BPLIB_CT_MAX_SEQ_RANGE_LEN || entry->SeqRangeLen % 2 == 0)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_SIZE_ERR;
    for (size_t i = 0; i < entry->SeqRangeLen; ++i)
    {
        if (BPLib_QCBOR_UInt64ParserImpl(ctx, &entry->SeqRange[i]) != BPLIB_SUCCESS ||
            entry->SeqRange[i] == 0 || entry->SeqRange[i] > BPLIB_CT_MAX_CCS_SEQUENCE_SPAN - span)
            return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_ERR;
        span += entry->SeqRange[i];
    }
    if (span - 1 > UINT64_MAX - entry->FirstSeqNum)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_ERR;
    if (array && BPLib_QCBOR_ExitArray(ctx) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_EXIT_ERR;
    return BPLIB_SUCCESS;
}

/** Check included ranges only. A gap in one set may carry another disposition.
 * Each interval was checked for overflow in DecodeCcsSequence. */
static bool CcsOverlap(const BPLib_CT_BundleSeqCollection_t *a,
                       const BPLib_CT_BundleSeqCollection_t *b)
{
    if (a->SeqId != b->SeqId || (!a->SeqId && (a->Destination.Node != b->Destination.Node ||
        a->Destination.Service != b->Destination.Service))) return false;
    uint64_t first = a->FirstSeqNum;
    for (size_t i = 0; i < a->SeqRangeLen; i += 2)
    {
        uint64_t second = b->FirstSeqNum;
        for (size_t j = 0; j < b->SeqRangeLen; j += 2)
        {
            if (first <= second + (b->SeqRange[j] - 1) && second <= first + (a->SeqRange[i] - 1))
                return true;
            if (j + 1 < b->SeqRangeLen) second += b->SeqRange[j] + b->SeqRange[j + 1];
        }
        if (i + 1 < a->SeqRangeLen) first += a->SeqRange[i] + a->SeqRange[i + 1];
    }
    return false;
}

/** Accept CCSDS 734.6-O-1 collections and the existing direct C triple.
 * Bound the flattened count across all map keys. Publish the count only
 * after the entire map validates so a bad tail cannot release a prefix. */
BPLib_Status_t BPLib_QCBOR_BundleSeqCollectionParserImpl(QCBORDecodeContext *ctx,
    BPLib_CT_BundleSeqCollection_t *Parsed, size_t *NumSeqCollections)
{
    QCBORItem item;
    size_t count = 0;
    if (NumSeqCollections == NULL) return BPLIB_NULL_PTR_ERROR;
    *NumSeqCollections = 0;
    if (ctx == NULL || Parsed == NULL) return BPLIB_NULL_PTR_ERROR;
    if (BPLib_QCBOR_EnterMap(ctx, &item) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_ENTER_MAP_ERR;
    size_t keys = item.val.uCount;
    /* Existing C storage images contain empty maps. They release nothing. */
    if (keys > BPLIB_CT_MAX_RECVD_SEQ_COLLECTIONS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_SIZE_ERR;

    bool seen[2] = {false, false};
    bool empty = false;
    for (size_t k = 0; k < keys; ++k)
    {
        if (BPLib_QCBOR_EnterDefiniteArray(ctx, &item) != BPLIB_SUCCESS)
            return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_ENTR_ARR_ERR;
        if (item.uLabelType != QCBOR_TYPE_INT64 || (item.label.int64 != 1 && item.label.int64 != -1))
            return BPLIB_CBOR_DEC_INV_DISP_CODE_ERR;
        BPLib_CT_DispositionCode_t code = (BPLib_CT_DispositionCode_t)item.label.int64;
        if ((int64_t)code != item.label.int64) return BPLIB_CBOR_DEC_INV_DISP_CODE_ERR;
        if (seen[code == 1]) return BPLIB_CBOR_DEC_INV_DISP_CODE_ERR;
        seen[code == 1] = true;
        size_t length = item.val.uCount;
        /* §3.3.3 permits empty periodic collections. They release nothing
         * and still consume their disposition key. */
        if (length == 0)
        {
            if ((count && Parsed[0].Legacy) || BPLib_QCBOR_ExitArray(ctx) != BPLIB_SUCCESS)
                return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_EXIT_ARR_ERR;
            empty = true;
            continue;
        }
        if (QCBORDecode_PeekNext(ctx, &item) != QCBOR_SUCCESS)
            return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_SIZE_ERR;
        /* A collection of three triples must not be mistaken for one triple. */
        bool nested = item.uDataType == QCBOR_TYPE_ARRAY;
        if ((empty && !nested) || (count && Parsed[0].Legacy == nested)) return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_SIZE_ERR;
        if (!nested && length != 3) return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_SIZE_ERR;
        size_t entries = nested ? length : 1;
        if (entries > BPLIB_CT_MAX_RECVD_SEQ_COLLECTIONS - count)
            return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_SIZE_ERR;
        for (size_t j = 0; j < entries; ++j)
        {
            if (nested && (BPLib_QCBOR_EnterDefiniteArray(ctx, &item) != BPLIB_SUCCESS ||
                           item.val.uCount != 3))
                return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_ENTR_ARR_ERR;
            BPLib_CT_BundleSeqCollection_t *entry = &Parsed[count];
            memset(entry, 0, sizeof(*entry));
            entry->DispositionCode = code;
            entry->Legacy = !nested;
            BPLib_Status_t status = DecodeCcsSequence(ctx, entry);
            if (status != BPLIB_SUCCESS) return status;
            for (size_t i = 0; i < count; ++i)
                if (CcsOverlap(&Parsed[i], entry)) return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_RNGE_ERR;
            if (nested && BPLib_QCBOR_ExitArray(ctx) != BPLIB_SUCCESS)
                return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_EXIT_ARR_ERR;
            ++count;
        }
        if (BPLib_QCBOR_ExitArray(ctx) != BPLIB_SUCCESS)
            return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_MAP_EXIT_ARR_ERR;
    }
    if (BPLib_QCBOR_ExitMap(ctx) != BPLIB_SUCCESS)
        return BPLIB_CBOR_DEC_TYPES_BNDL_SEQ_EXIT_MAP_ERR;
    *NumSeqCollections = count;
    return BPLIB_SUCCESS;
}
