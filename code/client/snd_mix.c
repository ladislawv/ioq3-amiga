/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
// snd_mix.c -- portable code to mix sounds for snd_dma.c

#include "client.h"
#include "snd_local.h"

static portable_samplepair_t paintbuffer[PAINTBUFFER_SIZE];
static int snd_vol;

int	*snd_p;
int	snd_linear_count;
short	*snd_out;

#if !id386	// if configured not to use asm

void S_WriteLinearBlastStereo16 (void)
{
	#if 0

	int	i;
	int	val;

	for (i=0 ; i<snd_linear_count ; i+=2)
	{
		val = snd_p[i]>>8;

		if (val > 0x7fff)
			snd_out[i] = 0x7fff;

		else if (val < -32768)
			snd_out[i] = -32768;

		else
			snd_out[i] = val;

		val = snd_p[i+1]>>8;

		if (val > 0x7fff)
			snd_out[i+1] = 0x7fff;

		else if (val < -32768)
			snd_out[i+1] = -32768;

		else
			snd_out[i+1] = val;
	}

	#else // ec-/Quake3e - optimization

	int	i;
	int	val;
	int	*src = snd_p;
	short	*dst = snd_out;

	for ( i=0 ; i<snd_linear_count ; i++, src++, dst++ )
	{
		val = *src>>8;

		if (val > 32767)
			*dst = 32767;

		else if (val < -32768)
			*dst = -32768;

		else
			*dst = val;
	}

		
	#endif
}

#elif defined(__GNUC__)
// uses snd_mixa.s
void S_WriteLinearBlastStereo16 (void);

#else

__declspec( naked ) void S_WriteLinearBlastStereo16 (void)
{
	__asm {

 push edi
 push ebx
 mov ecx,ds:dword ptr[snd_linear_count]
 mov ebx,ds:dword ptr[snd_p]
 mov edi,ds:dword ptr[snd_out]
LWLBLoopTop:
 mov eax,ds:dword ptr[-8+ebx+ecx*4]
 sar eax,8
 cmp eax,07FFFh
 jg LClampHigh
 cmp eax,0FFFF8000h
 jnl LClampDone
 mov eax,0FFFF8000h
 jmp LClampDone
LClampHigh:
 mov eax,07FFFh
LClampDone:
 mov edx,ds:dword ptr[-4+ebx+ecx*4]
 sar edx,8
 cmp edx,07FFFh
 jg LClampHigh2
 cmp edx,0FFFF8000h
 jnl LClampDone2
 mov edx,0FFFF8000h
 jmp LClampDone2
LClampHigh2:
 mov edx,07FFFh
LClampDone2:
 shl edx,16
 and eax,0FFFFh
 or edx,eax
 mov ds:dword ptr[-4+edi+ecx*2],edx
 sub ecx,2
 jnz LWLBLoopTop
 pop ebx
 pop edi
 ret
	}
}

#endif

void S_TransferStereo16 ( unsigned long *pbuf, int endtime )
{
	int	lpos;
	int	ls_paintedtime;
	
	snd_p = (int *) paintbuffer;
	ls_paintedtime = s_paintedtime;

	while ( ls_paintedtime < endtime )
	{
		// handle recirculating buffer issues
		lpos = ls_paintedtime & ( ( dma.samples >> 1 ) - 1 );

		snd_out = (short *) pbuf + ( lpos << 1 );

		snd_linear_count = ( dma.samples >> 1 ) - lpos;

		if (ls_paintedtime + snd_linear_count > endtime)
			snd_linear_count = endtime - ls_paintedtime;

		snd_linear_count <<= 1;

		// write a linear blast of samples
		S_WriteLinearBlastStereo16 ();

		snd_p += snd_linear_count;
		ls_paintedtime += ( snd_linear_count >> 1 );

		//if( CL_VideoRecording() ) // not now Cowcat
			//CL_WriteAVIAudioFrame( (byte *)snd_out, snd_linear_count << 1 );
	}
}

#ifdef AMIGAOS
/*
===================
S_TransferSplit8 (2026-12-03)

Paula's buffer: signed 8-bit, the right channel in the first half, the
left in the second. The buffer is in Chip RAM, where every write is a bus
cycle (slow from a PiStorm), so whole longwords are written where the
frames are aligned: four frames per write instead of one byte each.
clamp(p >> 8, -32768, 32767) >> 8 equals clamp(p >> 16, -128, 127).
The 68k is big endian: the lowest address is the longword's top byte.
===================
*/
#define S_CLIP8(v) ( (v) > 127 ? 127 : ( (v) < -128 ? -128 : (v) ) )

static void S_TransferSplit8( char *out, int endtime )
{
	const int	*p = (const int *) paintbuffer;
	int		half = dma.samples >> 1;
	int		frame = s_paintedtime & ( half - 1 );
	int		count = endtime - s_paintedtime;
	int		n, l, r, l1, r1, l2, r2, l3, r3;
	char		*ro, *lo;

	while ( count > 0 )
	{
		n = half - frame;

		if ( n > count )
			n = count;

		ro = out + frame;
		lo = out + half + frame;
		count -= n;
		frame = ( frame + n ) & ( half - 1 );

		while ( n > 0 && ( (unsigned long) ro & 3 ) )
		{
			l = p[0] >> 16; r = p[1] >> 16; p += 2;
			*ro++ = S_CLIP8(r);
			*lo++ = S_CLIP8(l);
			n--;
		}

		while ( n >= 4 )
		{
			l = p[0] >> 16; r = p[1] >> 16;
			l1 = p[2] >> 16; r1 = p[3] >> 16;
			l2 = p[4] >> 16; r2 = p[5] >> 16;
			l3 = p[6] >> 16; r3 = p[7] >> 16;
			p += 8;
			l = S_CLIP8(l); l1 = S_CLIP8(l1); l2 = S_CLIP8(l2); l3 = S_CLIP8(l3);
			r = S_CLIP8(r); r1 = S_CLIP8(r1); r2 = S_CLIP8(r2); r3 = S_CLIP8(r3);
			*(unsigned int *) ro = ( (unsigned int)(r & 0xff) << 24 ) | ( (r1 & 0xff) << 16 ) | ( (r2 & 0xff) << 8 ) | ( r3 & 0xff );
			*(unsigned int *) lo = ( (unsigned int)(l & 0xff) << 24 ) | ( (l1 & 0xff) << 16 ) | ( (l2 & 0xff) << 8 ) | ( l3 & 0xff );
			ro += 4; lo += 4;
			n -= 4;
		}

		while ( n > 0 )
		{
			l = p[0] >> 16; r = p[1] >> 16; p += 2;
			*ro++ = S_CLIP8(r);
			*lo++ = S_CLIP8(l);
			n--;
		}
	}
}
#endif

/*
===================
S_ClearDMARange (2026-12-03)

Silence in the DMA buffer from sample time start to end (less than the
buffer's length), so that a frame later than the mixed margin plays a gap
rather than the sound left there one buffer length ago.
===================
*/
void S_ClearDMARange( int start, int end )
{
	byte	*buf = dma.buffer;
	int	frames, bpf, pos, n, clear;

	if ( !buf || end <= start )
		return;

	#ifdef AMIGAOS
	clear = 0; // Amiga 8 bit output is signed
	#else
	clear = ( dma.samplebits == 8 ) ? 0x80 : 0;
	#endif

	if ( dma.splitchannels && dma.channels == 2 )
	{
		frames = dma.samples >> 1;
		bpf = dma.samplebits / 8;
	}

	else
	{
		frames = dma.samples / dma.channels;
		bpf = dma.channels * dma.samplebits / 8;
	}

	if ( end - start > frames )
		start = end - frames;

	while ( start < end )
	{
		pos = start & ( frames - 1 );
		n = frames - pos;

		if ( n > end - start )
			n = end - start;

		Com_Memset( buf + pos * bpf, clear, n * bpf );

		if ( dma.splitchannels && dma.channels == 2 )
			Com_Memset( buf + ( frames + pos ) * bpf, clear, n * bpf );

		start += n;
	}
}

/*
===================
S_TransferPaintBuffer

===================
*/
void S_TransferPaintBuffer( int endtime )
{
	int		out_idx;
	int		count;
	int		out_mask;
	int		*p;
	int		step;
	int		val;
	int		i;
	unsigned long	*pbuf;

	pbuf = (unsigned long *)dma.buffer;

	if ( s_testsound->integer )
	{
		// write a fixed sine wave
		count = ( endtime - s_paintedtime );

		for (i=0 ; i<count ; i++)
			paintbuffer[i].left = paintbuffer[i].right = sin((s_paintedtime+i) * 0.1) * 20000 * 256;
	}

	if ( dma.samplebits == 16 && dma.channels == 2 )
	{
		// optimized case
		S_TransferStereo16 (pbuf, endtime);
	}

	else
	{	// general case
		p = (int *) paintbuffer;
		count = ( endtime - s_paintedtime ) * dma.channels;

		out_mask = dma.samples - 1; 
		out_idx = ( s_paintedtime * dma.channels ) & out_mask;
		step = 3 - dma.channels;

		if ( dma.samplebits == 16 )
		{
			short *out = (short *) pbuf;

			while (count-- > 0)
			{
				val = *p >> 8;
				p+= step;

				if (val > 0x7fff)
					val = 0x7fff;

				else if (val < -32768)
					val = -32768;

				out[out_idx] = val;
				out_idx = (out_idx + 1) & out_mask;
			}
		}

		else if ( dma.samplebits == 8 )
		{
			#ifdef AMIGAOS // Cowcat

			// Amiga needs signed 8 bit data
			char *out = (char *) pbuf;

			if ( dma.splitchannels && dma.channels == 2 )
			{
				// Paula plays each half of the buffer on its own hardware
				// channel: first half = right, second half = left
				S_TransferSplit8( out, endtime );
			}

			else
			while ( count-- > 0 )
			{
				val = *p >> 8;
				p+= step;

				if (val > 0x7fff)
					val = 0x7fff;

				else if (val < (short)0x8000)
					val = (short)0x8000;

				out[out_idx] = (val/256);
				out_idx = (out_idx + 1) & out_mask;
			}

			#else

			unsigned char *out = (unsigned char *) pbuf;

			while ( count-- > 0 )
			{
				val = *p >> 8;
				p+= step;

				if (val > 0x7fff)
					val = 0x7fff;

				else if (val < -32768)
					val = -32768;

				out[out_idx] = (val>>8) + 128;
				out_idx = (out_idx + 1) & out_mask;
			}

			#endif
		}
	}
}


/*
===============================================================================

CHANNEL MIXING

===============================================================================
*/

static void S_PaintChannelFrom16_scalar( channel_t *ch, const sfx_t *sc, int count, int sampleOffset, int bufferOffset )
{
	int			data, aoff, boff;
	int			leftvol, rightvol;
	int			i, j;
	portable_samplepair_t	*samp;
	sndBuffer		*chunk;
	short			*samples;
	float			ooff, fdata, fdiv, fleftvol, frightvol;

	samp = &paintbuffer[ bufferOffset ];

	if ( ch->doppler )
	{
		sampleOffset = sampleOffset * ch->oldDopplerScale;
	}

	chunk = sc->soundData;

	while ( sampleOffset >= SND_CHUNK_SIZE )
	{
		chunk = chunk->next;
		sampleOffset -= SND_CHUNK_SIZE;

		if ( !chunk )
		{
			chunk = sc->soundData;
		}
	}

	if ( !ch->doppler || ch->dopplerScale == 1.0f )
	{
		leftvol = ch->leftvol*snd_vol;
		rightvol = ch->rightvol*snd_vol;
		samples = chunk->sndChunk;

		for ( i=0 ; i<count ; i++ )
		{
			data  = samples[sampleOffset++];
			samp[i].left += (data * leftvol)>>8;
			samp[i].right += (data * rightvol)>>8;

			if ( sampleOffset == SND_CHUNK_SIZE )
			{
				chunk = chunk->next;

				if( !chunk )
				{
					chunk = sc->soundData;
				}

				samples = chunk->sndChunk;
				sampleOffset = 0;
			}
		}
	}

	else
	{
		fleftvol = ch->leftvol*snd_vol;
		frightvol = ch->rightvol*snd_vol;

		ooff = sampleOffset;
		samples = chunk->sndChunk;
		
		for ( i=0 ; i<count ; i++ )
		{
			aoff = ooff;
			ooff = ooff + ch->dopplerScale;
			boff = ooff;
			fdata = 0;

			for ( j=aoff; j<boff; j++ )
			{
				if ( j == SND_CHUNK_SIZE )
				{
					chunk = chunk->next;

					if ( !chunk )
					{
						chunk = sc->soundData;
					}

					samples = chunk->sndChunk;
					ooff -= SND_CHUNK_SIZE;
				}
				
				fdata += samples[j&(SND_CHUNK_SIZE-1)];
			}

			fdiv = 256 * (boff-aoff);
			samp[i].left += (fdata * fleftvol)/fdiv;
			samp[i].right += (fdata * frightvol)/fdiv;
		}
	}
}

static void S_PaintChannelFrom16( channel_t *ch, const sfx_t *sc, int count, int sampleOffset, int bufferOffset )
{
	#if idppc_altivec
	if (com_altivec->integer)
	{
		// must be in a separate translation unit or G3 systems will crash.
		S_PaintChannelFrom16_altivec( paintbuffer, snd_vol, ch, sc, count, sampleOffset, bufferOffset );
		return;
	}
	#endif

	S_PaintChannelFrom16_scalar( ch, sc, count, sampleOffset, bufferOffset );
}

static void S_PaintChannelFromWavelet( channel_t *ch, sfx_t *sc, int count, int sampleOffset, int bufferOffset )
{
	int			data;
	int			leftvol, rightvol;
	int			i;
	portable_samplepair_t	*samp;
	sndBuffer		*chunk;
	short			*samples;

	leftvol = ch->leftvol*snd_vol;
	rightvol = ch->rightvol*snd_vol;

	i = 0;
	samp = &paintbuffer[ bufferOffset ];
	chunk = sc->soundData;

	while ( sampleOffset >= ( SND_CHUNK_SIZE_FLOAT * 4 ) )
	{
		chunk = chunk->next;
		sampleOffset -= ( SND_CHUNK_SIZE_FLOAT * 4 );
		i++;
	}

	if ( i!=sfxScratchIndex || sfxScratchPointer != sc )
	{
		S_AdpcmGetSamples( chunk, sfxScratchBuffer );
		sfxScratchIndex = i;
		sfxScratchPointer = sc;
	}

	samples = sfxScratchBuffer;

	for ( i=0 ; i<count ; i++ )
	{
		data  = samples[sampleOffset++];
		samp[i].left += (data * leftvol) >> 8;
		samp[i].right += (data * rightvol) >> 8;

		if ( sampleOffset == SND_CHUNK_SIZE * 2 )
		{
			chunk = chunk->next;
			decodeWavelet(chunk, sfxScratchBuffer);
			sfxScratchIndex++;
			sampleOffset = 0;
		}
	}
}

static void S_PaintChannelFromADPCM( channel_t *ch, sfx_t *sc, int count, int sampleOffset, int bufferOffset )
{
	int			data;
	int			leftvol, rightvol;
	int			i;
	portable_samplepair_t	*samp;
	sndBuffer		*chunk;
	short			*samples;

	leftvol = ch->leftvol*snd_vol;
	rightvol = ch->rightvol*snd_vol;

	i = 0;
	samp = &paintbuffer[ bufferOffset ];
	chunk = sc->soundData;

	if ( ch->doppler )
	{
		sampleOffset = sampleOffset*ch->oldDopplerScale;
	}

	while ( sampleOffset >= ( SND_CHUNK_SIZE * 4 ) )
	{
		chunk = chunk->next;
		sampleOffset -= ( SND_CHUNK_SIZE * 4 );
		i++;
	}

	if ( i != sfxScratchIndex || sfxScratchPointer != sc )
	{
		S_AdpcmGetSamples( chunk, sfxScratchBuffer );
		sfxScratchIndex = i;
		sfxScratchPointer = sc;
	}

	samples = sfxScratchBuffer;

	for ( i=0 ; i<count ; i++ )
	{
		data  = samples[sampleOffset++];
		samp[i].left += (data * leftvol) >> 8;
		samp[i].right += (data * rightvol) >> 8;

		if ( sampleOffset == SND_CHUNK_SIZE * 4 )
		{
			chunk = chunk->next;
			S_AdpcmGetSamples( chunk, sfxScratchBuffer);
			sampleOffset = 0;
			sfxScratchIndex++;
		}
	}
}

static void S_PaintChannelFromMuLaw( channel_t *ch, sfx_t *sc, int count, int sampleOffset, int bufferOffset )
{
	int			data;
	int			leftvol, rightvol;
	int			i;
	portable_samplepair_t	*samp;
	sndBuffer		*chunk;
	byte			*samples;
	float			ooff;

	leftvol = ch->leftvol*snd_vol;
	rightvol = ch->rightvol*snd_vol;

	samp = &paintbuffer[ bufferOffset ];
	chunk = sc->soundData;

	while ( sampleOffset >= ( SND_CHUNK_SIZE * 2 ) )
	{
		chunk = chunk->next;
		sampleOffset -= ( SND_CHUNK_SIZE * 2 );

		if (!chunk) {
			chunk = sc->soundData;
		}
	}

	if ( !ch->doppler )
	{
		samples = (byte *)chunk->sndChunk + sampleOffset;

		for ( i=0 ; i<count ; i++ )
		{
			data  = mulawToShort[*samples];
			samp[i].left += (data * leftvol) >> 8;
			samp[i].right += (data * rightvol) >> 8;
			samples++;

			if ( samples == (byte *)chunk->sndChunk + ( SND_CHUNK_SIZE * 2 ) )
			{
				chunk = chunk->next;
				samples = (byte *)chunk->sndChunk;
			}
		}
	}

	else
	{
		ooff = sampleOffset;
		samples = (byte *)chunk->sndChunk;

		for ( i=0 ; i<count ; i++ )
		{
			data  = mulawToShort[samples[(int)(ooff)]];
			ooff = ooff + ch->dopplerScale;
			samp[i].left += (data * leftvol) >> 8;
			samp[i].right += (data * rightvol) >> 8;

			if ( ooff >= SND_CHUNK_SIZE * 2 )
			{
				chunk = chunk->next;

				if ( !chunk )
				{
					chunk = sc->soundData;
				}

				samples = (byte *)chunk->sndChunk;
				ooff = 0.0;
			}
		}
	}
}

/*
===================
S_PaintChannels
===================
*/
void S_PaintChannels( int endtime )
{
	int		i;
	int		end;
	int		stream;
	channel_t	*ch;
	sfx_t		*sc;
	int		ltime, count;
	int		sampleOffset;

	snd_vol = s_volume->value*255;

	//Com_Printf ("%i to %i\n", s_paintedtime, endtime);

	while ( s_paintedtime < endtime )
	{
		// if paintbuffer is smaller than DMA buffer
		// we may need to fill it multiple times
		end = endtime;

		if ( endtime - s_paintedtime > PAINTBUFFER_SIZE )
		{
			end = s_paintedtime + PAINTBUFFER_SIZE;
		}

		// clear the paint buffer and mix any raw samples...
		// (only the part painted in this pass, 2026-12-03)
		Com_Memset(paintbuffer, 0, (end - s_paintedtime) * sizeof (paintbuffer[0]));

		for ( stream = 0; stream < MAX_RAW_STREAMS; stream++ )
		{
			if ( s_rawend[stream] >= s_paintedtime )
			{
				// copy from the streaming sound source
				const portable_samplepair_t *rawsamples = s_rawsamples[stream];
				const int stop = (end < s_rawend[stream]) ? end : s_rawend[stream];

				for ( i = s_paintedtime ; i < stop ; i++ )
				{
					const int s = i &( MAX_RAW_SAMPLES - 1 );
					paintbuffer[i-s_paintedtime].left += rawsamples[s].left;
					paintbuffer[i-s_paintedtime].right += rawsamples[s].right;
				}
			}
		}

		// paint in the channels.
		ch = s_channels;

		for ( i = 0; i < MAX_CHANNELS ; i++, ch++ )
		{		
			if ( !ch->thesfx || ( ch->leftvol < 0.25 && ch->rightvol < 0.25 ) )
			{
				continue;
			}

			ltime = s_paintedtime;
			sc = ch->thesfx;

			if ( sc->soundData == NULL || sc->soundLength == 0 )
			{
				continue;
			}

			sampleOffset = ltime - ch->startSample;
			count = end - ltime;

			if ( sampleOffset + count > sc->soundLength )
			{
				count = sc->soundLength - sampleOffset;
			}

			if ( count > 0 )
			{	
				if( sc->soundCompressionMethod == 1 )
				{
					S_PaintChannelFromADPCM (ch, sc, count, sampleOffset, ltime - s_paintedtime);
				}

				else if( sc->soundCompressionMethod == 2 )
				{
					S_PaintChannelFromWavelet (ch, sc, count, sampleOffset, ltime - s_paintedtime);
				}

				else if( sc->soundCompressionMethod == 3 )
				{
					S_PaintChannelFromMuLaw (ch, sc, count, sampleOffset, ltime - s_paintedtime);
				}

				else
				{
					S_PaintChannelFrom16 (ch, sc, count, sampleOffset, ltime - s_paintedtime);
				}
			}
		}

		// paint in the looped channels.
		ch = loop_channels;

		for ( i = 0; i < numLoopChannels ; i++, ch++ )
		{		
			if ( !ch->thesfx || ( !ch->leftvol && !ch->rightvol ) )
			{
				continue;
			}

			ltime = s_paintedtime;
			sc = ch->thesfx;

			if ( sc->soundData == NULL || sc->soundLength == 0 )
			{
				continue;
			}

			// we might have to make two passes if it
			// is a looping sound effect and the end of
			// the sample is hit
			do
			{
				sampleOffset = ( ltime % sc->soundLength );

				count = end - ltime;

				if ( sampleOffset + count > sc->soundLength )
				{
					count = sc->soundLength - sampleOffset;
				}

				if ( count > 0 )
				{	
					if( sc->soundCompressionMethod == 1 )
					{
						S_PaintChannelFromADPCM (ch, sc, count, sampleOffset, ltime - s_paintedtime);
					}

					else if( sc->soundCompressionMethod == 2 )
					{
						S_PaintChannelFromWavelet (ch, sc, count, sampleOffset, ltime - s_paintedtime);
					}

					else if( sc->soundCompressionMethod == 3 )
					{
						S_PaintChannelFromMuLaw (ch, sc, count, sampleOffset, ltime - s_paintedtime);
					}

					else
					{
						S_PaintChannelFrom16 (ch, sc, count, sampleOffset, ltime - s_paintedtime);
					}

					ltime += count;
				}

			} while ( ltime < end );
		}

		// transfer out according to DMA format
		S_TransferPaintBuffer( end );
		s_paintedtime = end;
	}
}
