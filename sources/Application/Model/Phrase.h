#ifndef _PHRASE_H_
#define _PHRASE_H_

#include "Foundation/Types/Types.h"
#define PHRASE_COUNT 0xFF
#define NO_MORE_PHRASE 0x100

class Phrase {
public:
	Phrase() ;
	~Phrase() ;
	unsigned short GetNext() ;
	bool IsUsed(uchar i) { return isUsed_[i] ; } ;
	void SetUsed(uchar c) ;
	void ClearAllocation() ;

	uchar *note_ ;
    uchar *velocity_;
    uchar *instr_ ;
	FourCC *cmd1_ ;
	ushort *param1_ ;
	FourCC *cmd2_ ;
	ushort *param2_ ;
    FourCC *cmd3_;
    ushort *param3_;

    enum { FX_COUNT = 3 };
    FourCC *commands(int lane) {
        return lane == 0 ? cmd1_ : lane == 1 ? cmd2_ : cmd3_;
    }
    ushort *parameters(int lane) {
        return lane == 0 ? param1_ : lane == 1 ? param2_ : param3_;
    }
private:
	bool isUsed_[PHRASE_COUNT] ;

} ;

#endif
