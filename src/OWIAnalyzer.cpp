#include "OWIAnalyzer.h"
#include "OWIAnalyzerSettings.h"
#include <AnalyzerChannelData.h>
#include <AnalyzerHelpers.h>

namespace
{
const U32 kStartHighMinUs = 0;
const U32 kStartHighMaxUs = 10;
const U32 kStartLowMinUs = 35;
const U32 kStartLowMaxUs = 70;

const U32 kReadLeadHighMinUs = 60;
const U32 kReadLeadHighMaxUs = 100;
const U32 kReadLeadLowMinUs = 10;
const U32 kReadLeadLowMaxUs = 25;

const U32 kStopHighMinUs = 35;
const U32 kStopHighMaxUs = 70;
const U32 kStopLowMinUs = 180;
const U32 kStopLowMaxUs = 320;

const U32 kStopIdleThresholdUs = 200;

bool IsInRange( U32 value, U32 minimum, U32 maximum )
{
	return value >= minimum && value <= maximum;
}

U32 SamplesToMicroseconds( U64 samples, U32 sample_rate_hz )
{
	return static_cast<U32>( ( samples * 1000000ULL + sample_rate_hz / 2 ) / sample_rate_hz );
}

U64 PackPulseTimings( U32 high_time_us, U32 low_time_us )
{
	return ( static_cast<U64>( high_time_us ) << 32 ) | low_time_us;
}

enum OWIFrameType ClassifyPulse( U32 high_time_us, U32 low_time_us )
{
	if( IsInRange( high_time_us, kStartHighMinUs, kStartHighMaxUs ) &&
		IsInRange( low_time_us, kStartLowMinUs, kStartLowMaxUs ) )
		return StartPulse;

	if( high_time_us >= kStopIdleThresholdUs || low_time_us >= kStopIdleThresholdUs )
		return StopPulse;

	if( IsInRange( high_time_us, kStopHighMinUs, kStopHighMaxUs ) &&
		IsInRange( low_time_us, kStopLowMinUs, kStopLowMaxUs ) )
		return StopPulse;

	if( IsInRange( high_time_us, kReadLeadHighMinUs, kReadLeadHighMaxUs ) &&
		IsInRange( low_time_us, kReadLeadLowMinUs, kReadLeadLowMaxUs ) )
		return ReadLeadPulse;

	return high_time_us > low_time_us ? WriteOneBit : WriteZeroBit;
}
}

OWIAnalyzer::OWIAnalyzer()
:	Analyzer2(),
	mSettings( new OWIAnalyzerSettings() ),
	mSimulationInitilized( false ),
	mPacketOpen( false )
{
	SetAnalyzerSettings( mSettings.get() );
}

OWIAnalyzer::~OWIAnalyzer()
{
	KillThread();
}

void OWIAnalyzer::SetupResults()
{
	mResults.reset( new OWIAnalyzerResults( this, mSettings.get() ) );
	SetAnalyzerResults( mResults.get() );
	mResults->AddChannelBubblesWillAppearOn( mSettings->mInputChannel );
	mPacketOpen = false;
}

void OWIAnalyzer::addFrame( const Frame& frame )
{
	mResults->AddFrame( frame );
	mResults->CommitResults();
	ReportProgress( frame.mEndingSampleInclusive );
}

void OWIAnalyzer::startPacketIfNeeded()
{
	if( mPacketOpen == false )
		mPacketOpen = true;
}

void OWIAnalyzer::addOWIPulse( U32 high_time_us, U32 low_time_us, enum OWIFrameType type, U64 start, U64 end )
{
	Frame frame;
	frame.mData1 = PackPulseTimings( high_time_us, low_time_us );
	frame.mFlags = 0;
	frame.mType = type;
	frame.mStartingSampleInclusive = start;
	frame.mEndingSampleInclusive = end;

	if( type == StartPulse )
	{
		if( mPacketOpen )
			mResults->CommitPacketAndStartNewPacket();
		mPacketOpen = true;
	}
	else if( type != StopPulse )
	{
		startPacketIfNeeded();
	}

	addFrame( frame );

	if( type == StopPulse )
	{
		startPacketIfNeeded();
		mResults->CommitPacketAndStartNewPacket();
		mPacketOpen = false;
	}
}

void OWIAnalyzer::addErrorFrame( U32 high_time_us, U32 low_time_us, U64 start, U64 end, OWIErrorType error_type )
{
	Frame frame;
	frame.mData1 = PackPulseTimings( high_time_us, low_time_us );
	frame.mFlags = DISPLAY_AS_ERROR_FLAG | ( 1 << error_type );
	frame.mType = ErrorPulse;
	frame.mStartingSampleInclusive = start;
	frame.mEndingSampleInclusive = end;

	startPacketIfNeeded();
	addFrame( frame );
}

void OWIAnalyzer::WorkerThread()
{
	mSampleRateHz = GetSampleRate();
	mSerial = GetAnalyzerChannelData( mSettings->mInputChannel );
	mPacketOpen = false;

	if( mSerial->GetBitState() == BIT_HIGH )
		mSerial->AdvanceToNextEdge();
	mSerial->AdvanceToNextEdge();
	U64 starting_sample = mSerial->GetSampleNumber();

	for( ; ; )
	{
		U64 falling_sample;
		U64 ending_sample;
		U32 high_time_us;
		U32 low_time_us;
		enum OWIFrameType frame_type;

		CheckIfThreadShouldExit();

		starting_sample = mSerial->GetSampleNumber();
		mSerial->AdvanceToNextEdge();
		falling_sample = mSerial->GetSampleNumber();
		mSerial->AdvanceToNextEdge();
		ending_sample = mSerial->GetSampleNumber();

		high_time_us = SamplesToMicroseconds( falling_sample - starting_sample, mSampleRateHz );
		low_time_us = SamplesToMicroseconds( ending_sample - falling_sample, mSampleRateHz );
		frame_type = ClassifyPulse( high_time_us, low_time_us );

		if( frame_type == UnknownPulse )
			addErrorFrame( high_time_us, low_time_us, starting_sample, ending_sample, TimingError );
		else
			addOWIPulse( high_time_us, low_time_us, frame_type, starting_sample, ending_sample );

		if( frame_type == StopPulse )
		{
			mSerial->AdvanceToNextEdge();
			mSerial->AdvanceToNextEdge();
		}
	}
}

bool OWIAnalyzer::NeedsRerun()
{
	return false;
}

U32 OWIAnalyzer::GenerateSimulationData( U64 minimum_sample_index, U32 device_sample_rate, SimulationChannelDescriptor** simulation_channels )
{
	if( mSimulationInitilized == false )
	{
		mSimulationDataGenerator.Initialize( GetSimulationSampleRate(), mSettings.get() );
		mSimulationInitilized = true;
	}

	return mSimulationDataGenerator.GenerateSimulationData( minimum_sample_index, device_sample_rate, simulation_channels );
}

U32 OWIAnalyzer::GetMinimumSampleRateHz()
{
	return 10000000;
}

const char* OWIAnalyzer::GetAnalyzerName() const
{
	return "OWI";
}

const char* GetAnalyzerName()
{
	return "OWI";
}

Analyzer* CreateAnalyzer()
{
	return new OWIAnalyzer();
}

void DestroyAnalyzer( Analyzer* analyzer )
{
	delete analyzer;
}
