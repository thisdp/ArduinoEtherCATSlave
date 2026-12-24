/**
* \addtogroup SSC-Device SSC-Device
* @{
*/

/**
\file SSC-DeviceObjects
\author ET9300Utilities.ApplicationHandler (Version 1.3.6.0) | EthercatSSC@beckhoff.com

\brief SSC-Device specific objects<br>
\brief NOTE : This file will be overwritten if a new object dictionary is generated!<br>
*/

#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
#define PROTO
#else
#define PROTO extern
#endif
/******************************************************************************
*                    Object 0x1600 : DOChannels process data mapping
******************************************************************************/
/**
* \addtogroup 0x1600 0x1600 | DOChannels process data mapping
* @{
* \brief Object 0x1600 (DOChannels process data mapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Reference to 0x7000.1<br>
* SubIndex 2 - Reference to 0x7000.2<br>
* SubIndex 3 - Reference to 0x7000.3<br>
* SubIndex 4 - Padding entry (13Bit)<br>
* SubIndex 5 - Reference to 0x7000.5<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1600[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }, /* Subindex1 - Reference to 0x7000.1 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }, /* Subindex2 - Reference to 0x7000.2 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }, /* Subindex3 - Reference to 0x7000.3 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }, /* Subindex4 - Padding entry (13Bit) */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }}; /* Subindex5 - Reference to 0x7000.5 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1600[] = "DOChannels process data mapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 - Reference to 0x7000.1 */
UINT32 SI2; /* Subindex2 - Reference to 0x7000.2 */
UINT32 SI3; /* Subindex3 - Reference to 0x7000.3 */
UINT32 SI4; /* Subindex4 - Padding entry (13Bit) */
UINT32 SI5; /* Subindex5 - Reference to 0x7000.5 */
} OBJ_STRUCT_PACKED_END
TOBJ1600;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1600 DOChannelsProcessDataMapping0x1600
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={5,0x70000101,0x70000201,0x70000301,0x0000000D,0x70000510}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1A00 : DIChannel process data mapping
******************************************************************************/
/**
* \addtogroup 0x1A00 0x1A00 | DIChannel process data mapping
* @{
* \brief Object 0x1A00 (DIChannel process data mapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Reference to 0x6000.1<br>
* SubIndex 2 - Reference to 0x6000.2<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1A00[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }, /* Subindex1 - Reference to 0x6000.1 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }}; /* Subindex2 - Reference to 0x6000.2 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1A00[] = "DIChannel process data mapping\000"
"SubIndex 001\000"
"SubIndex 002\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 - Reference to 0x6000.1 */
UINT32 SI2; /* Subindex2 - Reference to 0x6000.2 */
} OBJ_STRUCT_PACKED_END
TOBJ1A00;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1A00 DIChannelProcessDataMapping0x1A00
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={2,0x60000110,0x60000210}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1C12 : SyncManager 2 assignment
******************************************************************************/
/**
* \addtogroup 0x1C12 0x1C12 | SyncManager 2 assignment
* @{
* \brief Object 0x1C12 (SyncManager 2 assignment) definition
*/
#ifdef _OBJD_
/**
* \brief Entry descriptions<br>
* 
* Subindex 0<br>
* Subindex 1 - n (the same entry description is used)<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1C12[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }};

/**
* \brief Object name definition<br>
* For Subindex 1 to n the syntax 'Subindex XXX' is used
*/
OBJCONST UCHAR OBJMEM aName0x1C12[] = "SyncManager 2 assignment\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;  /**< \brief Subindex 0 */
UINT16 aEntries[1];  /**< \brief Subindex 1 - 1 */
} OBJ_STRUCT_PACKED_END
TOBJ1C12;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1C12 sRxPDOassign
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={1,{0x1601}}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1C13 : SyncManager 3 assignment
******************************************************************************/
/**
* \addtogroup 0x1C13 0x1C13 | SyncManager 3 assignment
* @{
* \brief Object 0x1C13 (SyncManager 3 assignment) definition
*/
#ifdef _OBJD_
/**
* \brief Entry descriptions<br>
* 
* Subindex 0<br>
* Subindex 1 - n (the same entry description is used)<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1C13[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }};

/**
* \brief Object name definition<br>
* For Subindex 1 to n the syntax 'Subindex XXX' is used
*/
OBJCONST UCHAR OBJMEM aName0x1C13[] = "SyncManager 3 assignment\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;  /**< \brief Subindex 0 */
UINT16 aEntries[1];  /**< \brief Subindex 1 - 1 */
} OBJ_STRUCT_PACKED_END
TOBJ1C13;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1C13 sTxPDOassign
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={1,{0x1A01}}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6000 : DIChannel
******************************************************************************/
/**
* \addtogroup 0x6000 0x6000 | DIChannel
* @{
* \brief Object 0x6000 (DIChannel) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - BTN<br>
* SubIndex 2 - ADCVal<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x6000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - BTN */
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex2 - ADCVal */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x6000[] = "DIChannel\000"
"BTN\000"
"ADCVal\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT16 BTN; /* Subindex1 - BTN */
UINT16 ADCVal; /* Subindex2 - ADCVal */
} OBJ_STRUCT_PACKED_END
TOBJ6000;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ6000 DIChannel0x6000
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={2,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x7000 : DOChannels
******************************************************************************/
/**
* \addtogroup 0x7000 0x7000 | DOChannels
* @{
* \brief Object 0x7000 (DOChannels) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - LED1<br>
* SubIndex 2 - LED2<br>
* SubIndex 3 - LED3<br>
* SubIndex 4<br>
* SubIndex 5 - DACVal<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x7000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_BOOLEAN , 0x1 , ACCESS_READ | OBJACCESS_RXPDOMAPPING }, /* Subindex1 - LED1 */
{ DEFTYPE_BOOLEAN , 0x1 , ACCESS_READ | OBJACCESS_RXPDOMAPPING }, /* Subindex2 - LED2 */
{ DEFTYPE_BOOLEAN , 0x1 , ACCESS_READ | OBJACCESS_RXPDOMAPPING }, /* Subindex3 - LED3 */
{ DEFTYPE_NULL , 0xD , 0x0000 }, /* Subindex4 */
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | OBJACCESS_RXPDOMAPPING }}; /* Subindex5 - DACVal */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x7000[] = "DOChannels\000"
"LED1\000"
"LED2\000"
"LED3\000"
"\000"
"DACVal\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
BOOLEAN(LED1); /* Subindex1 - LED1 */
BOOLEAN(LED2); /* Subindex2 - LED2 */
BOOLEAN(LED3); /* Subindex3 - LED3 */
ALIGN13(SI4) /* Subindex4 */
UINT16 DACVal; /* Subindex5 - DACVal */
} OBJ_STRUCT_PACKED_END
TOBJ7000;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ7000 DOChannels0x7000
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={5,0,0,0,0,0}
#endif
;
/** @}*/









/* ==================================================================== *//*  CiA402 / vendor objects (generated by tools/make_objdict.py)        *//* ==================================================================== */

/* ---- 0x1601 : RxPDO BLDC 16 bytes (16 bytes) ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x1601[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x1601[] = "RxPDO BLDC 16 bytes\000"
"SubIndex 001\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 aEntries[6];
} OBJ_STRUCT_PACKED_END TOBJ1601;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

PROTO TOBJ1601 pdoMap0x1601
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={6,{0x60400010,0x60600008,0x607A0020,0x60FF0020,0x60710010,0x00000018}}
#endif
;

/* ---- 0x1A01 : TxPDO BLDC 16 bytes (16 bytes) ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x1A01[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x1A01[] = "TxPDO BLDC 16 bytes\000"
"SubIndex 001\000\377";
#endif //#ifdef _OBJD_

#ifndef _SSC_DEVICE_OBJECTS_H_
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 aEntries[7];
} OBJ_STRUCT_PACKED_END TOBJ1A01;
#endif //#ifndef _SSC_DEVICE_OBJECTS_H_

PROTO TOBJ1A01 pdoMap0x1A01
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
={7,{0x60410010,0x60610008,0x60640020,0x606C0020,0x60770010,0x603F0010,0x00000008}}
#endif
;

/* ---- 0x603F : Error code ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x603F[] = {
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x603F[] = "Error code\000\377";
#endif //#ifdef _OBJD_

PROTO UINT16 obj0x603F
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6040 : Controlword ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6040[] = {
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x6040[] = "Controlword\000\377";
#endif //#ifdef _OBJD_

PROTO UINT16 obj0x6040
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6041 : Statusword ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6041[] = {
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x6041[] = "Statusword\000\377";
#endif //#ifdef _OBJD_

PROTO UINT16 obj0x6041
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6060 : Modes of operation ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6060[] = {
{ DEFTYPE_INTEGER8 , 0x08 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x6060[] = "Modes of operation\000\377";
#endif //#ifdef _OBJD_

PROTO INT8 obj0x6060
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6061 : Modes of operation display ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6061[] = {
{ DEFTYPE_INTEGER8 , 0x08 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x6061[] = "Modes of operation display\000\377";
#endif //#ifdef _OBJD_

PROTO INT8 obj0x6061
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6064 : Position actual value ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6064[] = {
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x6064[] = "Position actual value\000\377";
#endif //#ifdef _OBJD_

PROTO INT32 obj0x6064
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x606C : Velocity actual value ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x606C[] = {
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x606C[] = "Velocity actual value\000\377";
#endif //#ifdef _OBJD_

PROTO INT32 obj0x606C
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6071 : Target torque ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6071[] = {
{ DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x6071[] = "Target torque\000\377";
#endif //#ifdef _OBJD_

PROTO INT16 obj0x6071
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x6077 : Torque actual value ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x6077[] = {
{ DEFTYPE_INTEGER16 , 0x10 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x6077[] = "Torque actual value\000\377";
#endif //#ifdef _OBJD_

PROTO INT16 obj0x6077
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x607A : Target position ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x607A[] = {
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x607A[] = "Target position\000\377";
#endif //#ifdef _OBJD_

PROTO INT32 obj0x607A
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x60FF : Target velocity ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x60FF[] = {
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x60FF[] = "Target velocity\000\377";
#endif //#ifdef _OBJD_

PROTO INT32 obj0x60FF
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x2000 : Pole pairs ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2000[] = {
{ DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x2000[] = "Pole pairs\000\377";
#endif //#ifdef _OBJD_

PROTO UINT8 obj0x2000
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=7
#endif
;

/* ---- 0x2001 : Encoder resolution ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2001[] = {
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x2001[] = "Encoder resolution\000\377";
#endif //#ifdef _OBJD_

PROTO UINT32 obj0x2001
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=4096
#endif
;

/* ---- 0x2002 : Current loop Kp ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2002[] = {
{ DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x2002[] = "Current loop Kp\000\377";
#endif //#ifdef _OBJD_

PROTO INT16 obj0x2002
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=100
#endif
;

/* ---- 0x2003 : Current loop Ki ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2003[] = {
{ DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE } };
OBJCONST UCHAR OBJMEM aName0x2003[] = "Current loop Ki\000\377";
#endif //#ifdef _OBJD_

PROTO INT16 obj0x2003
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=20
#endif
;

/* ---- 0x2004 : Bus voltage ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2004[] = {
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x2004[] = "Bus voltage\000\377";
#endif //#ifdef _OBJD_

PROTO UINT16 obj0x2004
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

/* ---- 0x2005 : Fault code ---- */
#ifdef _OBJD_
OBJCONST TSDOINFOENTRYDESC OBJMEM asEntryDesc0x2005[] = {
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ } };
OBJCONST UCHAR OBJMEM aName0x2005[] = "Fault code\000\377";
#endif //#ifdef _OBJD_

PROTO UINT16 obj0x2005
#if defined(_SSC_DEVICE_) && (_SSC_DEVICE_ == 1)
=0
#endif
;

#ifdef _OBJD_
TOBJECT    OBJMEM ApplicationObjDic[] = {
/* Object 0x1600 */
{NULL , NULL ,  0x1600 , {DEFTYPE_PDOMAPPING , 5 | (OBJCODE_REC << 8)} , asEntryDesc0x1600 , aName0x1600 , &DOChannelsProcessDataMapping0x1600, NULL , NULL , 0x0000 },
/* Object 0x1A00 */
{NULL , NULL ,  0x1A00 , {DEFTYPE_PDOMAPPING , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x1A00 , aName0x1A00 , &DIChannelProcessDataMapping0x1A00, NULL , NULL , 0x0000 },
/* Object 0x1C12 */
{NULL , NULL ,  0x1C12 , {DEFTYPE_UNSIGNED16 , 1 | (OBJCODE_ARR << 8)} , asEntryDesc0x1C12 , aName0x1C12 , &sRxPDOassign, NULL , NULL , 0x0000 },
/* Object 0x1C13 */
{NULL , NULL ,  0x1C13 , {DEFTYPE_UNSIGNED16 , 1 | (OBJCODE_ARR << 8)} , asEntryDesc0x1C13 , aName0x1C13 , &sTxPDOassign, NULL , NULL , 0x0000 },
/* Object 0x6000 */
{NULL , NULL ,  0x6000 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x6000 , aName0x6000 , &DIChannel0x6000, NULL , NULL , 0x0000 },
/* Object 0x7000 */
{NULL , NULL ,  0x7000 , {DEFTYPE_RECORD , 5 | (OBJCODE_REC << 8)} , asEntryDesc0x7000 , aName0x7000 , &DOChannels0x7000, NULL , NULL , 0x0000 },
/* Object 0x1601 */
{NULL , NULL ,  0x1601 , {DEFTYPE_PDOMAPPING , 6 | (OBJCODE_REC << 8)} , asEntryDesc0x1601 , aName0x1601 , &pdoMap0x1601, NULL , NULL , 0x0000 },
/* Object 0x1A01 */
{NULL , NULL ,  0x1A01 , {DEFTYPE_PDOMAPPING , 7 | (OBJCODE_REC << 8)} , asEntryDesc0x1A01 , aName0x1A01 , &pdoMap0x1A01, NULL , NULL , 0x0000 },
/* Object 0x603F */
{NULL , NULL ,  0x603F , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x603F , aName0x603F , &obj0x603F, NULL , NULL , 0x0000 },
/* Object 0x6040 */
{NULL , NULL ,  0x6040 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6040 , aName0x6040 , &obj0x6040, NULL , NULL , 0x0000 },
/* Object 0x6041 */
{NULL , NULL ,  0x6041 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6041 , aName0x6041 , &obj0x6041, NULL , NULL , 0x0000 },
/* Object 0x6060 */
{NULL , NULL ,  0x6060 , {DEFTYPE_INTEGER8 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6060 , aName0x6060 , &obj0x6060, NULL , NULL , 0x0000 },
/* Object 0x6061 */
{NULL , NULL ,  0x6061 , {DEFTYPE_INTEGER8 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6061 , aName0x6061 , &obj0x6061, NULL , NULL , 0x0000 },
/* Object 0x6064 */
{NULL , NULL ,  0x6064 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6064 , aName0x6064 , &obj0x6064, NULL , NULL , 0x0000 },
/* Object 0x606C */
{NULL , NULL ,  0x606C , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x606C , aName0x606C , &obj0x606C, NULL , NULL , 0x0000 },
/* Object 0x6071 */
{NULL , NULL ,  0x6071 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6071 , aName0x6071 , &obj0x6071, NULL , NULL , 0x0000 },
/* Object 0x6077 */
{NULL , NULL ,  0x6077 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x6077 , aName0x6077 , &obj0x6077, NULL , NULL , 0x0000 },
/* Object 0x607A */
{NULL , NULL ,  0x607A , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x607A , aName0x607A , &obj0x607A, NULL , NULL , 0x0000 },
/* Object 0x60FF */
{NULL , NULL ,  0x60FF , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x60FF , aName0x60FF , &obj0x60FF, NULL , NULL , 0x0000 },
/* Object 0x2000 */
{NULL , NULL ,  0x2000 , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x2000 , aName0x2000 , &obj0x2000, NULL , NULL , 0x0000 },
/* Object 0x2001 */
{NULL , NULL ,  0x2001 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x2001 , aName0x2001 , &obj0x2001, NULL , NULL , 0x0000 },
/* Object 0x2002 */
{NULL , NULL ,  0x2002 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x2002 , aName0x2002 , &obj0x2002, NULL , NULL , 0x0000 },
/* Object 0x2003 */
{NULL , NULL ,  0x2003 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x2003 , aName0x2003 , &obj0x2003, NULL , NULL , 0x0000 },
/* Object 0x2004 */
{NULL , NULL ,  0x2004 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x2004 , aName0x2004 , &obj0x2004, NULL , NULL , 0x0000 },
/* Object 0x2005 */
{NULL , NULL ,  0x2005 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , asEntryDesc0x2005 , aName0x2005 , &obj0x2005, NULL , NULL , 0x0000 },
{NULL, NULL, 0xFFFF, {0, 0}, NULL, NULL, NULL, NULL, NULL, 0x0000}};
#endif    //#ifdef _OBJD_
#undef PROTO

/** @}*/
#define _SSC_DEVICE_OBJECTS_H_
