/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_json.h"                                      *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_json subsystem. BREADTH-FIRST STUB PASS - see     *
*  CLAUDE.md and pd_api_sys.h's header comment for the field-typedef pattern.  *
*                                                                              *
*  Two more by-value -> pointer conversions beyond PDRect/LCDRect:             *
*   - `json_value` is {type; union{...}} = 2 words (a union's size is its      *
*     largest member - still 1 word here since every member is scalar/        *
*     pointer sized - plus the `type` tag field makes the whole struct 2       *
*     words). The real API passes/returns it BY VALUE constantly              *
*     (json_intValue(json_value value), didDecodeTableValue(..., json_value   *
*     value)) - every one of those becomes a `json_value*` parameter here.    *
*   - `json_reader` is {read fn ptr; userdata ptr} = 2 words, passed by value  *
*     into `decode()` in the real API - same fix, `json_reader*`.             *
*  `json_encoder`'s C bitfields (`int pretty : 1; ... depth : 29;`) have no    *
*  Vircon32 equivalent (VIRCON32_C_DIALECT.md: "No bit-fields") - expanded to  *
*  plain separate int fields, functionally identical, just not packed.        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_JSON_H
    #define PD_API_JSON_H

    #include "pd_api_core.h"
// *****************************************************************************


typedef int json_value_type;
#define kJSONNull    0
#define kJSONTrue    1
#define kJSONFalse   2
#define kJSONInteger 3
#define kJSONFloat   4
#define kJSONString  5
#define kJSONArray   6
#define kJSONTable   7

union JsonValueData
{
    int intval;
    float floatval;
    int* stringval;
    void* arrayval;
    void* tableval;
};

struct json_value
{
    int type;
    JsonValueData data;
};

// convenience accessors - real API passes json_value BY VALUE here; converted
// to pointer (see file header). Implemented for real since they're trivial.
int json_intValue( json_value* value )
{
    if( value->type == kJSONInteger ) return value->data.intval;
    if( value->type == kJSONFloat )   return (int)value->data.floatval;
    if( value->type == kJSONTrue )    return 1;
    return 0;
}

float json_floatValue( json_value* value )
{
    if( value->type == kJSONInteger ) return (float)value->data.intval;
    if( value->type == kJSONFloat )   return value->data.floatval;
    if( value->type == kJSONTrue )    return 1.0;
    return 0.0;
}

bool json_boolValue( json_value* value )
{
    if( value->type == kJSONString )
      return (value->data.stringval[0] != 0);

    return (json_intValue( value ) != 0);
}

int* json_stringValue( json_value* value )
{
    if( value->type == kJSONString ) return value->data.stringval;
    return NULL;
}


// -----------------------------------------------------------------------------
//   DECODER
// -----------------------------------------------------------------------------

struct json_decoder;

typedef void(json_decoder*, int*, int) Json_DecodeErrorFunc;                          // (decoder, error, linenum)
typedef void(json_decoder*, int*, json_value_type) Json_WillDecodeSublistFunc;        // (decoder, name, type)
typedef int(json_decoder*, int*) Json_ShouldDecodeTableValueForKeyFunc;               // (decoder, key)
typedef void(json_decoder*, int*, json_value*) Json_DidDecodeTableValueFunc;          // was: json_value BY VALUE
typedef int(json_decoder*, int) Json_ShouldDecodeArrayValueAtIndexFunc;               // (decoder, pos)
typedef void(json_decoder*, int, json_value*) Json_DidDecodeArrayValueFunc;           // was: json_value BY VALUE
typedef void*(json_decoder*, int*, json_value_type) Json_DidDecodeSublistFunc;        // (decoder, name, type)

struct json_decoder
{
    Json_DecodeErrorFunc* decodeError;

    Json_WillDecodeSublistFunc* willDecodeSublist;
    Json_ShouldDecodeTableValueForKeyFunc* shouldDecodeTableValueForKey;
    Json_DidDecodeTableValueFunc* didDecodeTableValue;
    Json_ShouldDecodeArrayValueAtIndexFunc* shouldDecodeArrayValueAtIndex;
    Json_DidDecodeArrayValueFunc* didDecodeArrayValue;
    Json_DidDecodeSublistFunc* didDecodeSublist;

    void* userdata;
    int returnString;
    int* path;
};

void json_setTableDecode( json_decoder* decoder,
    Json_WillDecodeSublistFunc* willDecodeSublist,
    Json_DidDecodeTableValueFunc* didDecodeTableValue,
    Json_DidDecodeSublistFunc* didDecodeSublist )
{
    decoder->didDecodeTableValue = didDecodeTableValue;
    decoder->didDecodeArrayValue = NULL;
    decoder->willDecodeSublist = willDecodeSublist;
    decoder->didDecodeSublist = didDecodeSublist;
}

void json_setArrayDecode( json_decoder* decoder,
    Json_WillDecodeSublistFunc* willDecodeSublist,
    Json_DidDecodeArrayValueFunc* didDecodeArrayValue,
    Json_DidDecodeSublistFunc* didDecodeSublist )
{
    decoder->didDecodeTableValue = NULL;
    decoder->didDecodeArrayValue = didDecodeArrayValue;
    decoder->willDecodeSublist = willDecodeSublist;
    decoder->didDecodeSublist = didDecodeSublist;
}

// fill buffer, return words written or -1 on end of data (was uint8_t* buf, bytes)
typedef int(void*, int*, int) json_readFunc;

struct json_reader
{
    json_readFunc* read;
    void* userdata;
};

// -----------------------------------------------------------------------------
//   ENCODER
// -----------------------------------------------------------------------------

typedef void(void*, int*, int) json_writeFunc;                        // (userdata, str, len)

struct json_encoder;

typedef void(json_encoder*) Json_StartArrayFunc;
typedef void(json_encoder*) Json_AddArrayMemberFunc;
typedef void(json_encoder*) Json_EndArrayFunc;
typedef void(json_encoder*) Json_StartTableFunc;
typedef void(json_encoder*, int*, int) Json_AddTableMemberFunc;      // (encoder, name, len)
typedef void(json_encoder*) Json_EndTableFunc;
typedef void(json_encoder*) Json_WriteNullFunc;
typedef void(json_encoder*) Json_WriteFalseFunc;
typedef void(json_encoder*) Json_WriteTrueFunc;
typedef void(json_encoder*, int) Json_WriteIntFunc;
typedef void(json_encoder*, float) Json_WriteFloatFunc;               // was "double num" - no distinct double type
typedef void(json_encoder*, int*, int) Json_WriteStringFunc;          // (encoder, str, len)

// NOT in the real API: startedTable/startedArray alone can't correctly track
// "does this nesting level need a leading comma before its next member" once
// tables/arrays nest, because entering a child level resets them and
// clobbers the parent's own tracking. This fixed-depth stack (indexed by
// json_encoder's `depth`) is the shim's own fix for that - see
// shim/pd_impl_json.h's encoder functions.
#define PD_JSON_MAX_DEPTH 32

struct json_encoder
{
    json_writeFunc* writeStringFunc;
    void* userdata;

    // was C bitfields (pretty:1, startedTable:1, startedArray:1, depth:29) -
    // no bit-field support in this dialect, expanded to plain int fields
    int pretty;
    int startedTable;
    int startedArray;
    int depth;

    int[PD_JSON_MAX_DEPTH] memberWrittenStack;

    Json_StartArrayFunc* startArray;
    Json_AddArrayMemberFunc* addArrayMember;
    Json_EndArrayFunc* endArray;
    Json_StartTableFunc* startTable;
    Json_AddTableMemberFunc* addTableMember;
    Json_EndTableFunc* endTable;
    Json_WriteNullFunc* writeNull;
    Json_WriteFalseFunc* writeFalse;
    Json_WriteTrueFunc* writeTrue;
    Json_WriteIntFunc* writeInt;
    Json_WriteFloatFunc* writeDouble;
    Json_WriteStringFunc* writeString;
};

// -----------------------------------------------------------------------------
//   ROOT playdate_json
// -----------------------------------------------------------------------------

typedef void(json_encoder*, json_writeFunc*, void*, int) Json_InitEncoderFunc;
typedef int(json_decoder*, json_reader*, json_value*) Json_DecodeFunc;         // was: json_reader BY VALUE
typedef int(json_decoder*, int*, json_value*) Json_DecodeStringFunc;           // (functions, jsonString, outval)

struct playdate_json
{
    Json_InitEncoderFunc* initEncoder;

    Json_DecodeFunc* decode;
    Json_DecodeStringFunc* decodeString;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
