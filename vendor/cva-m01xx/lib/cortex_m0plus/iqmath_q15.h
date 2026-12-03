/*
 * Copyright (c) 2022, Shenzhen CVA Innovation CO.,LTD
 * All rights reserved.
 *
 * Shenzhen CVA Innovation CO.,LTD (CVA chip) is supplying this file for use
 * exclusively with CVA's microcontroller products. This file can be freely
 * distributed within development tools that are supporting such microcontroller
 * products.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 * OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 * CVA SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 * OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 */

#ifndef _IQMATH_Q15_H_
#define _IQMATH_Q15_H_

/*! \brief This is the custom implementation of IQ math library.
 *         It's strongly related to the platform.
 *
 * \note This is a fix-point Q15 math library
 *       The IQ type is int16_t. Please be careful about the value range.
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdlib.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

#define MATH_PI                    (3.1415926535897932384626433832795f)
#define MATH_2PI                   (6.283185307179586476925286766559f)
#define MATH_ONE_OVER_THREE        (0.3333333333f)
#define MATH_ONE_OVER_SQRT_THREE   (0.5773502692f)
#define MATH_SQRT_THREE_OVER_TWO   (0.8660254038f)

#define IQMATH_ONE_OVER_THREE      (10923)
#define IQMATH_ONE_OVER_SQRT_THREE (18919)
#define IQMATH_SQRT_THREE_OVER_TWO (28378)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

typedef int16_t _iq;

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

#define _IQmpy2(A)          ((A) << 1)
#define _IQmpy4(A)          ((A) << 2)
#define _IQmpy8(A)          ((A) << 3)
#define _IQmpy16(A)         ((A) << 4)
#define _IQmpy32(A)         ((A) << 5)
#define _IQmpy64(A)         ((A) << 6)

#define _IQdiv2(A)          ((A) >> 1)
#define _IQdiv4(A)          ((A) >> 2)
#define _IQdiv8(A)          ((A) >> 3)
#define _IQdiv16(A)         ((A) >> 4)
#define _IQdiv32(A)         ((A) >> 5)
#define _IQdiv64(A)         ((A) >> 6)

#define _IQ(A)              ((int16_t)((A > 0.9999695f ? 0.9999695f : (A < -1.0f ? -1.0f : A))*32768.0L))

#define _IQtoF(A)           ((float)(A)*0.00003050082352f)

#define __max(A, B)         (A > B ? A : B)
#define __min(A, B)         (A < B ? A : B)

#define _IQsat(A, Pos, Neg) (__max(((__min((A), (Pos)))), (Neg)))

#define _IQtoQ15(A)         ((int16_t)(A))
#define _IQtoQ14(A)         ((int16_t)(A) >> 1)
#define _IQtoQ13(A)         ((int16_t)(A) >> 2)
#define _IQtoQ12(A)         ((int16_t)(A) >> 3)
#define _IQtoQ11(A)         ((int16_t)(A) >> 4)
#define _IQtoQ10(A)         ((int16_t)(A) >> 5)
#define _IQtoQ9(A)          ((int16_t)(A) >> 6)
#define _IQtoQ8(A)          ((int16_t)(A) >> 7)
#define _IQtoQ7(A)          ((int16_t)(A) >> 8)
#define _IQtoQ6(A)          ((int16_t)(A) >> 9)
#define _IQtoQ5(A)          ((int16_t)(A) >> 10)
#define _IQtoQ4(A)          ((int16_t)(A) >> 11)
#define _IQtoQ3(A)          ((int16_t)(A) >> 12)
#define _IQtoQ2(A)          ((int16_t)(A) >> 13)
#define _IQtoQ1(A)          ((int16_t)(A) >> 14)

#define _Q15toIQ(A)         ((int16_t)(A))
#define _Q14toIQ(A)         ((int16_t)(A) << 1)
#define _Q13toIQ(A)         ((int16_t)(A) << 2)
#define _Q12toIQ(A)         ((int16_t)(A) << 3)
#define _Q11toIQ(A)         ((int16_t)(A) << 4)
#define _Q10toIQ(A)         ((int16_t)(A) << 5)
#define _Q9toIQ(A)          ((int16_t)(A) << 6)
#define _Q8toIQ(A)          ((int16_t)(A) << 7)
#define _Q7toIQ(A)          ((int16_t)(A) << 8)
#define _Q6toIQ(A)          ((int16_t)(A) << 9)
#define _Q5toIQ(A)          ((int16_t)(A) << 10)
#define _Q4toIQ(A)          ((int16_t)(A) << 11)
#define _Q3toIQ(A)          ((int16_t)(A) << 12)
#define _Q2toIQ(A)          ((int16_t)(A) << 13)
#define _Q1toIQ(A)          ((int16_t)(A) << 14)

#define _IQmpy(A, B)        ((int16_t)(((int32_t)(A) * (int32_t)(B)) >> 15))

#define _IQdiv(A, B)        (B == 0 ? 0x7FFF : ((int16_t)((((int32_t)(A)) << 15) / (B))))

#define _IQfrac(A)          ((A) >= 0 ? ((A)&32767) : (-((-A) & 32767)))

extern int16_t _IQsinPU(int16_t A);

#define _IQcosPU(A) (_IQsinPU(A + 8192))

extern int16_t _IQatan2PU(int16_t A, int16_t B);

extern int16_t _IQsqrt(int16_t A);

#define _IQmag(A, B) _IQsqrt(_IQmpy(A, A) + _IQmpy(B, B))

#define _IQabs(A)    (((A) < 0) ? (-A) : (A))

#ifdef __cplusplus
}
#endif /* extern "C" */

#endif /* _IQMATH_Q15_H_ */
