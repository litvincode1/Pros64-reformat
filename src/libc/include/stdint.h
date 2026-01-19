#ifndef _STDINT_H
#define _STDINT_H

typedef signed char          int8_t;
typedef unsigned char        uint8_t;

typedef short                int16_t;
typedef unsigned short       uint16_t;

typedef int                  int32_t;
typedef unsigned int         uint32_t;

typedef long                 int64_t;
typedef unsigned long        uint64_t;

typedef int8_t               int_least8_t;
typedef uint8_t              uint_least8_t;
typedef int16_t              int_least16_t;
typedef uint16_t             uint_least16_t;
typedef int32_t              int_least32_t;
typedef uint32_t             uint_least32_t;
typedef int64_t              int_least64_t;
typedef uint64_t             uint_least64_t;

typedef int8_t               int_fast8_t;
typedef uint8_t              uint_fast8_t;
typedef long                 int_fast16_t;
typedef unsigned long        uint_fast16_t;
typedef long                 int_fast32_t;
typedef unsigned long        uint_fast32_t;
typedef int64_t              int_fast64_t;
typedef uint64_t             uint_fast64_t;

typedef long                 intptr_t;
typedef unsigned long        uintptr_t;

typedef long                 intmax_t;
typedef unsigned long        uintmax_t;

#define INT8_MIN            (-128)
#define INT8_MAX            (127)
#define UINT8_MAX           (255)

#define INT64_MIN           (-9223372036854775807L - 1L)
#define INT64_MAX           (9223372036854775807L)
#define UINT64_MAX          (18446744073709551615UL)

#ifndef SIZE_MAX
    #if __SIZEOF_SIZE_T__ == 8
        #define SIZE_MAX 18446744073709551615ULL
    #elif __SIZEOF_SIZE_T__ == 4
        #define SIZE_MAX 4294967295UL
    #else
        #define SIZE_MAX 65535UL
    #endif
#endif

#define INTPTR_MIN          INT64_MIN
#define INTPTR_MAX          INT64_MAX
#define UINTPTR_MAX         UINT64_MAX

#endif /* _STDINT_H */