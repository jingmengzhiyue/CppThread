
#ifndef	_HTKMsgLooper_h_
#define	_HTKMsgLooper_h_
//#include "stdafx.h"
#include "Tel_struct.h"
#include "TB_SLAB_L2.h"
#include "AutoSQL.h"
const int   MAX_POSTRACK = 20000;	 //钢坯位置轨迹最大数量
const int   FceLen = 46500;	 //炉长（包括过渡梁）



class HTKMsgLooper : public MsgLooper
{

public:
	HTKMsgLooper();
	virtual ~HTKMsgLooper();
	TIMER_DATA timer1;
	TIMER_DATA timer2;
	TIMER_DATA timer3;
	TIMER_DATA timer4;

	int Walk_Lock[5];
	void CopySlabTemp(TEMP_DIST Tin, TEMP_DIST& Tout, double* vTemp);
	void Dispatcher(const Message& RecvMsg);
	void Cycle(WORD Timer);
	//void SlabCharge(Database &dba, const char * SlabNo1, const char * SlabNo2, int FceNo, float ChargePos, float ChargeTemp1, float ChargeTemp2);
	void SlabCharge(Database& dba, int FceNo, int FceRow);
	void SlabCharge(Database& dba, char* SlabNo, int FceNo, int FceRow, int ChargePosX, int ChargePosY, int ChargeTemp);
	void SlabCharge(Database& dba, int FceNo, int FceRow, char* SlabNo);
	void DataCharge(Database& dba, char* SlabNo, int FceNo, int FceRow);
	void SlabCharge(Database& dba, int FceNo);

	void SlabPosition(Database& dba, char* SlabNo, int FceNo, int FceRow);

	void SlabChargeBack(Database& dba, int FceNo);
	//void SlabLoacation(Database &dba, const char * SlabNo, int FceNo, int Row, float Loacation1, float Loacation2, float Loacation3);
	void SlabWalk(Database& dba, int FceNo, int Walk);

	//void SlabDischarge(Database &dba, int FceNo, int Row);	

	void SlabReject(Database& dba, char* SlabNo);
	void SlabRejectHMI(Database& dba, char* SlabNo);
	void SlabDischarge(Database& dba, int FceNo, char* SlabNo);

	void NextDisSlab_Tel(Database& dba);
	void SlabDisChargeBack(Database& dba, const char* SlabNo);
	void SaveToTBPRODUCT(Database& dba);

	void Recorde_FCE_Para_Log(int Fce_No, Database& dba);

	void SaveTempHisCurve(Database& dba);
	void Receive_PDI(Database& dba);
	void Set_FceHeadSlab_Info(Database& dba, int Fce, int Status);

	bool CanBeamWalkOnChargePri(Database& dba, int FceNo);
	void SetBeamWalk(Database& dba, int FceNo, int Status);
	void BeamWalkForward(Database& dba, int FceNo, int Status);

	void SetChargeOrder(int FceNo);
	void SetDisChargeOrder(int FceNo);
	void SetDisChargeOrder(Database& dba, char* SlabNo);
	//FormatString select_TRACK_MATERIAL_exisit(int FceNo);
	void updateDischargeSequence(Database& dba);
	void  Tel_PDS_4207_Multis(Database& dba);
	void  Tel_PDS_4207_Double(Database& dba, char* SlabNo1, char* SlabNo2);
	void  Tel_PDS_4207(Database& dba, char* SlabNo);

	void Check_ChargeTel(Database& dba);
	void Receive_ReChargeTel(Database& dba, Tel_F2PH03 Tel_Data);
	//
private:
	Database	dba;

};

void ReadAllTags();
#endif