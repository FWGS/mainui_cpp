/*
gbxtest.h - checks and exit codes of the Gearbox GUI tests

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/
#pragma once
#ifndef GBXTEST_H
#define GBXTEST_H

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_iChecks, g_iFailures;

#define CHECK( cond ) \
	do \
	{ \
		g_iChecks++; \
		if( !( cond )) \
		{ \
			g_iFailures++; \
			printf( "FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond ); \
		} \
	} while( 0 )

#define CHECK_STR( a, b ) \
	do \
	{ \
		const char *a_ = ( a ), *b_ = ( b ); \
		g_iChecks++; \
		if( strcmp( a_, b_ )) \
		{ \
			g_iFailures++; \
			printf( "FAILED %s:%d: %s is \"%s\", not \"%s\"\n", __FILE__, __LINE__, #a, a_, b_ ); \
		} \
	} while( 0 )

#define CHECK_INT( a, b ) \
	do \
	{ \
		int a_ = ( a ), b_ = ( b ); \
		g_iChecks++; \
		if( a_ != b_ ) \
		{ \
			g_iFailures++; \
			printf( "FAILED %s:%d: %s is %d, not %d\n", __FILE__, __LINE__, #a, a_, b_ ); \
		} \
	} while( 0 )

#define CHECK_NEAR( a, b ) \
	do \
	{ \
		double a_ = ( a ), b_ = ( b ); \
		g_iChecks++; \
		if( fabs( a_ - b_ ) > 0.001 ) \
		{ \
			g_iFailures++; \
			printf( "FAILED %s:%d: %s is %g, not %g\n", __FILE__, __LINE__, #a, a_, b_ ); \
		} \
	} while( 0 )

// as in the engine's tests: the number of the first failed test above, how many of its checks failed below
enum
{
	RESULT_TEST_SHIFT = 4,
	RESULT_MAX_FAILED = 15,
	RESULT_MAX_TESTS = 15,
};

inline int Result( int test, int failed )
{
	return ( test << RESULT_TEST_SHIFT ) | ( failed < RESULT_MAX_FAILED ? failed : RESULT_MAX_FAILED );
}

typedef void ( *test_t )( void );

// runs every test and prints how many checks failed; the exit code of the program
template<size_t count>
inline int RunTests( const test_t ( &tests )[count] )
{
	static_assert( count <= RESULT_MAX_TESTS, "the exit code has room for 15 tests, split the program" );
	int result = 0;

	setvbuf( stdout, NULL, _IONBF, 0 );

	for( size_t i = 0; i < count; i++ )
	{
		int before = g_iFailures;

		tests[i]();

		if( g_iFailures > before && !result )
			result = Result( (int)i + 1, g_iFailures - before );
	}

	printf( "built-in tests: %d checks, %d failed\n", g_iChecks, g_iFailures );
	return result;
}

#endif // GBXTEST_H
