/******************************************************************************
 * XASMOS - tipos de ancho fijo del kernel (portable)
 * Path: source/kerncall/include/xtypes.h
 *
 * El kernel no depende de ningún firmware para sus tipos. Los cargadores
 * (UEFI y BIOS) y el kernel comparten estas definiciones.
 ******************************************************************************/
#ifndef XASMOS_XTYPES_H
#define XASMOS_XTYPES_H

typedef unsigned char      UINT8;
typedef unsigned short     UINT16;
typedef unsigned int       UINT32;
typedef unsigned long long UINT64;
typedef unsigned long long UINTN;
typedef signed long long   INT64;

#endif
