#include "OWISimulationDataGenerator.h"
#include "OWIAnalyzerSettings.h"

#include <AnalyzerHelpers.h>

namespace
{
const U32 kWriteOneHighUs = 80;
const U32 kWriteOneLowUs = 30;
const U32 kWriteZeroHighUs = 30;
const U32 kWriteZeroLowUs = 80;
const U32 kStartHighUs = 1;
const U32 kStartLowUs = 50;
const U32 kReadLeadHighUs = 80;
const U32 kReadLeadLowUs = 20;
const U32 kStopHighUs = 50;
const U32 kStopLowUs = 250;
const U32 kInterFrameLowUs = 200;
const U8 kWritePattern[] = { 1, 0, 1, 0, 0, 1, 1, 0 };
const U8 kReadbackPattern[] = { 0, 1, 1, 0, 1, 0, 0, 1 };

U32 MicrosecondsToSamples( U32 time_us, U32 sample_rate_hz )
{
	return ( time_us * sample_rate_hz + 999999 ) / 1000000;
}
}

OWISimulationDataGenerator::OWISimulationDataGenerator()
{
}

OWISimulationDataGenerator::~OWISimulationDataGenerator()
{
}

void OWISimulationDataGenerator::Initialize( U32 simulation_sample_rate, OWIAnalyzerSettings* settings )
{
	mSimulationSampleRateHz = simulation_sample_rate;
	mSettings = settings;

	mSerialSimulationData.SetChannel( settings->mInputChannel );
	mSerialSimulationData.SetSampleRate( simulation_sample_rate );
	mSerialSimulationData.SetInitialBitState( BIT_LOW );
}

U32 OWISimulationDataGenerator::GenerateSimulationData( U64 largest_sample_requested, U32 sample_rate, SimulationChannelDescriptor** simulation_channel )
{
	U64 adjusted_largest_sample_requested = AnalyzerHelpers::AdjustSimulationTargetSample( largest_sample_requested, sample_rate, mSimulationSampleRateHz );

	while( mSerialSimulationData.GetCurrentSampleNumber() < adjusted_largest_sample_requested )
	{
		CreateSimulationFrame();
	}

	*simulation_channel = &mSerialSimulationData;
	return 1;
}

void OWISimulationDataGenerator::AddPulse( U32 high_time_us, U32 low_time_us )
{
	mSerialSimulationData.Transition();
	mSerialSimulationData.Advance( MicrosecondsToSamples( high_time_us, mSimulationSampleRateHz ) );
	mSerialSimulationData.Transition();
	mSerialSimulationData.Advance( MicrosecondsToSamples( low_time_us, mSimulationSampleRateHz ) );
}

void OWISimulationDataGenerator::AddStopPulse( U32 trailing_low_time_us )
{
	mSerialSimulationData.Transition();
	mSerialSimulationData.Advance( MicrosecondsToSamples( kStopHighUs, mSimulationSampleRateHz ) );
	mSerialSimulationData.Transition();
	mSerialSimulationData.Advance( MicrosecondsToSamples( kStopLowUs, mSimulationSampleRateHz ) );
	mSerialSimulationData.Transition();
	mSerialSimulationData.Advance( MicrosecondsToSamples( kStopHighUs, mSimulationSampleRateHz ) );
	mSerialSimulationData.Transition();
	mSerialSimulationData.Advance( MicrosecondsToSamples( trailing_low_time_us, mSimulationSampleRateHz ) );
}

void OWISimulationDataGenerator::CreateSimulationFrame()
{
	U32 i;

	AddPulse( kStartHighUs, kStartLowUs );

	for( i = 0; i < sizeof( kWritePattern ) / sizeof( kWritePattern[0] ); ++i )
	{
		if( kWritePattern[i] == 0 )
			AddPulse( kWriteZeroHighUs, kWriteZeroLowUs );
		else
			AddPulse( kWriteOneHighUs, kWriteOneLowUs );
	}

	AddPulse( kReadLeadHighUs, kReadLeadLowUs );

	for( i = 0; i < sizeof( kReadbackPattern ) / sizeof( kReadbackPattern[0] ); ++i )
	{
		if( kReadbackPattern[i] == 0 )
			AddPulse( kWriteZeroHighUs, kWriteZeroLowUs );
		else
			AddPulse( kWriteOneHighUs, kWriteOneLowUs );
	}

	AddStopPulse( kInterFrameLowUs );
}
