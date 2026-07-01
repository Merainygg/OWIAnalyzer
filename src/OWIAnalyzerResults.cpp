#include "OWIAnalyzerResults.h"
#include <AnalyzerHelpers.h>
#include "OWIAnalyzer.h"
#include "OWIAnalyzerSettings.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <map>
#include <vector>

namespace
{
std::map<enum OWIFrameType, std::string> TypeMap;

U32 GetHighTimeUs( Frame frame )
{
	return static_cast<U32>( frame.mData1 >> 32 );
}

U32 GetLowTimeUs( Frame frame )
{
	return static_cast<U32>( frame.mData1 & 0xffffffff );
}

const char* GetTypeName( enum OWIFrameType type )
{
	return TypeMap[type].c_str();
}

bool IsBitFrame( Frame frame )
{
	return frame.mType == WriteZeroBit || frame.mType == WriteOneBit;
}

U8 GetBitValue( Frame frame )
{
	return frame.mType == WriteOneBit ? 1 : 0;
}

std::string FormatBitsAsBytes( const std::vector<U8>& bits )
{
	std::ostringstream ss;
	size_t i;
	size_t full_byte_count = bits.size() / 8;
	size_t remaining_bit_count = bits.size() % 8;

	if( bits.empty() )
		return "none";

	for( i = 0; i < full_byte_count; ++i )
	{
		U8 value = 0;
		size_t bit_index;

		for( bit_index = 0; bit_index < 8; ++bit_index )
			value = static_cast<U8>( ( value << 1 ) | bits[i * 8 + bit_index] );

		if( i != 0 )
			ss << " ";

		ss << "0x" << std::uppercase << std::hex << std::setw( 2 ) << std::setfill( '0' ) << static_cast<U32>( value );
		ss << std::dec;
	}

	if( remaining_bit_count != 0 )
	{
		size_t partial_index;

		if( full_byte_count != 0 )
			ss << " ";

		ss << "partial(" << remaining_bit_count << ")=";
		for( partial_index = full_byte_count * 8; partial_index < bits.size(); ++partial_index )
			ss << static_cast<U32>( bits[partial_index] );
	}

	return ss.str();
}

std::vector<std::string> BuildPacketByteLines( OWIAnalyzerResults* results, U64 packet_id )
{
	std::vector<std::string> lines;
	std::vector<U8> write_bits;
	std::vector<U8> read_bits;
	std::vector<U8>* current_bits = &write_bits;
	U64 frameid;
	U64 frameid_end;

	results->GetFramesContainedInPacket( packet_id, &frameid, &frameid_end );

	while( frameid <= frameid_end )
	{
		Frame frame = results->GetFrame( frameid );

		if( IsBitFrame( frame ) )
		{
			current_bits->push_back( GetBitValue( frame ) );
		}
		else if( frame.mType == ReadLeadPulse )
		{
			current_bits = &read_bits;
		}

		++frameid;
	}

	if( write_bits.empty() == false )
		lines.push_back( std::string( "WRITE bytes: " ) + FormatBitsAsBytes( write_bits ) );

	if( read_bits.empty() == false )
		lines.push_back( std::string( "READ bytes: " ) + FormatBitsAsBytes( read_bits ) );

	if( lines.empty() )
		lines.push_back( "No data bits" );

	return lines;
}

std::string BuildPacketByteSummary( OWIAnalyzerResults* results, U64 packet_id )
{
	std::vector<std::string> lines = BuildPacketByteLines( results, packet_id );
	std::ostringstream ss;
	size_t i;

	for( i = 0; i < lines.size(); ++i )
	{
		if( i != 0 )
			ss << " | ";
		ss << lines[i];
	}

	return ss.str();
}

bool TryFindPacketIdForFrame( OWIAnalyzerResults* results, U64 frame_index, U64* packet_id )
{
	U64 packet_count = results->GetNumPackets();
	U64 current_packet;

	for( current_packet = 0; current_packet < packet_count; ++current_packet )
	{
		U64 frameid_begin;
		U64 frameid_end;

		results->GetFramesContainedInPacket( current_packet, &frameid_begin, &frameid_end );
		if( frame_index >= frameid_begin && frame_index <= frameid_end )
		{
			*packet_id = current_packet;
			return true;
		}
	}

	return false;
}
}

OWIAnalyzerResults::OWIAnalyzerResults( OWIAnalyzer* analyzer, OWIAnalyzerSettings* settings )
:	AnalyzerResults(),
	mSettings( settings ),
	mAnalyzer( analyzer )
{
	InitializeTypeMap();
}

OWIAnalyzerResults::~OWIAnalyzerResults()
{
}

void OWIAnalyzerResults::InitializeTypeMap(void)
{
	TypeMap[StartPulse] = "START";
	TypeMap[WriteZeroBit] = "WRITE_0";
	TypeMap[WriteOneBit] = "WRITE_1";
	TypeMap[ReadLeadPulse] = "READ_LEAD";
	TypeMap[StopPulse] = "STOP";
	TypeMap[UnknownPulse] = "UNKNOWN";
	TypeMap[ErrorPulse] = "ERROR";
}

std::string OWIAnalyzerResults::FrameToString(Frame frame, DisplayBase display_base)
{
	(void)display_base;
	std::stringstream ss;
	U32 high_time_us = GetHighTimeUs( frame );
	U32 low_time_us = GetLowTimeUs( frame );

	switch( frame.mType )
	{
		case StartPulse:
			ss << "START";
			break;
		case WriteZeroBit:
			ss << "BIT 0";
			break;
		case WriteOneBit:
			ss << "BIT 1";
			break;
		case ReadLeadPulse:
			ss << "READ LEAD";
			break;
		case StopPulse:
			ss << "STOP";
			break;
		case UnknownPulse:
			ss << "UNKNOWN";
			break;
		case ErrorPulse:
			ss << "TIMING ERROR";
			break;
	}

	ss << " H=" << high_time_us << "us L=" << low_time_us << "us";
	return ss.str();
}

void OWIAnalyzerResults::GenerateBubbleText( U64 frame_index, Channel& channel, DisplayBase display_base )
{
	(void)channel;
	//we only need to pay attention to 'channel' if we're making bubbles for more than one channel (as set by AddChannelBubblesWillAppearOn)
	ClearResultStrings();
	Frame frame = GetFrame( frame_index );
	U64 packet_id;

	switch( frame.mType )
	{
		case WriteZeroBit:
			AddResultString( "0" );
			AddResultString( "BIT 0" );
			break;
		case WriteOneBit:
			AddResultString( "1" );
			AddResultString( "BIT 1" );
			break;
		case StartPulse:
			AddResultString( "START" );
			break;
		case ReadLeadPulse:
			AddResultString( "READ" );
			AddResultString( "READ LEAD" );
			break;
		case StopPulse:
			AddResultString( "STOP" );
			if( TryFindPacketIdForFrame( this, frame_index, &packet_id ) )
				AddResultString( BuildPacketByteSummary( this, packet_id ).c_str() );
			break;
		case UnknownPulse:
			AddResultString( "UNKNOWN" );
			break;
		case ErrorPulse:
			AddResultString( "ERROR" );
			break;
	}

	AddResultString(FrameToString(frame, display_base).c_str());
}

void OWIAnalyzerResults::GenerateExportFile( const char* file, DisplayBase display_base, U32 export_type_user_id )
{
	(void)display_base;
	(void)export_type_user_id;
	U64 number_of_packets = GetNumPackets();
	U64 trigger_sample = mAnalyzer->GetTriggerSample();
	U32 sample_rate = mAnalyzer->GetSampleRate();

	std::ofstream file_stream( file, std::ios::out );

	file_stream << "Time [s],Type,High [us],Low [us],Packet Byte View" << std::endl;

	for( U64 i=0; i < number_of_packets; i++ )
	{
		U64 frameid;
		U64 frameid_end;
		bool is_first_frame = true;
		std::string packet_summary = BuildPacketByteSummary( this, i );

		GetFramesContainedInPacket(i, &frameid, &frameid_end);

		while (frameid <= frameid_end)
		{
			Frame frame = GetFrame(frameid);
			char time_str[128];
			AnalyzerHelpers::GetTimeString( frame.mStartingSampleInclusive, trigger_sample, sample_rate, time_str, 128 );

			file_stream << time_str
				<< ", " << GetTypeName( (enum OWIFrameType)frame.mType )
				<< ", " << GetHighTimeUs( frame )
				<< ", " << GetLowTimeUs( frame )
				<< ", " << ( is_first_frame ? packet_summary : "" )
				<< std::endl;

			is_first_frame = false;
			frameid++;
		}

		if( UpdateExportProgressAndCheckForCancel( i, number_of_packets ) == true )
		{
			file_stream.close();
			return;
		}
		file_stream << "------, ------, ------, ------, ------" << std::endl;
	}

	file_stream.close();
}

void OWIAnalyzerResults::GenerateFrameTabularText( U64 frame_index, DisplayBase display_base )
{
	ClearTabularText();

	Frame frame = GetFrame( frame_index );
	U64 packet_id;

	AddTabularText(FrameToString(frame, display_base).c_str());

	if( frame.mType == StopPulse && TryFindPacketIdForFrame( this, frame_index, &packet_id ) )
		AddTabularText( BuildPacketByteSummary( this, packet_id ).c_str() );
}

void OWIAnalyzerResults::GeneratePacketTabularText( U64 packet_id, DisplayBase display_base )
{
	(void)display_base;
	std::vector<std::string> lines = BuildPacketByteLines( this, packet_id );
	size_t i;

	ClearTabularText();

	for( i = 0; i < lines.size(); ++i )
		AddTabularText( lines[i].c_str() );
}

void OWIAnalyzerResults::GenerateTransactionTabularText( U64 transaction_id, DisplayBase display_base )
{
	(void)transaction_id;
	(void)display_base;
	//not supported
}
