#include "stdafx.h"
#include "HTKMsgLooper.h"
#include <windows.h>
#include <cstdlib>
#include <thread>
#include "telegram.h"
#include "Bx_Send_Tel.h"


//#include "fceinfo.h"
//#include "SlabInfo.h" 

__int64 T_Receive_SB;
TimeStamp Receive_SB_Time;
FormatString s;
char ChargeRollSlab[20][20];

int flag = 1;
int num = 0;
int AutoChargeNum = 0;
int Fce_Temp_Log_Num = 0;


HTKMsgLooper::HTKMsgLooper() :dba("dba.udl")
{
	T_Receive_SB = Receive_SB_Time.Now();
	timer1.Elapse = 3000;
	::AddTimer(1001, CycleType, timer1);

	timer2.Elapse = 2000;
	::AddTimer(1002, CycleType, timer2);

	timer3.Elapse = 10000;
	::AddTimer(1003, CycleType, timer3);

	timer4.Elapse = 5000;
	::AddTimer(1004, CycleType, timer4);

	for (int i = 0; i < 20; i++)
	{
		strcpy(ChargeRollSlab[i], "$");
	}

}

HTKMsgLooper::~HTKMsgLooper()
{
}

void HTKMsgLooper::Cycle(WORD Timer)
{
	FormatString	s;
	//Database	dba("dba.udl");


	try
	{
		switch (Timer)
		{
		case 1001:
		{

			Check_ChargeTel(dba);
			break;
		}
		case 1002:
		{
			/*  SetBeamWalk(dba, 2,1);
			  SetBeamWalk(dba, 3, 1);
			  SetBeamWalk(dba, 4, 1);*/

			Walk_Lock[1] = 0;
			Walk_Lock[2] = 0;
			Walk_Lock[3] = 0;
			Walk_Lock[4] = 0;

			static int counter = 1111;
			char buffer[20] = { 0 };



			int written = snprintf(buffer, 20, "%d", counter++);

			WriteTagString("HFML_DS.SlabNO", buffer);
			WriteTagLong("HFML_DS.Flags", 1);
			static int temp = 100;

			WriteTagLong("FCE_MAP.AvgTemp1", ++temp % 1000);
			WriteTagLong("FCE_MAP.TagTemp1", ++temp % 1000);
			WriteTagLong("FCE_MAP.ASpaTemp1", ++temp % 1000);
			WriteTagLong("FCE_MAP.BSpaTemp1", ++temp % 1000);

			WriteTagLong("FCE_MAP.ASpaTemp70", ++temp % 1000);
			WriteTagLong("FCE_MAP.BSpaTemp70", ++temp % 1000);
			WriteTagLong("FCE_MAP.CSpaTemp70", ++temp % 1000);

			static int temp2 = 300;

			WriteTagLong("FCE_SET.L2TSET11", ++temp2 % 2000);
			WriteTagLong("FCE_SET.L2TSET12", ++temp2 % 2000);
			WriteTagLong("FCE_SET.L2TSET21", ++temp2 % 2000);

			static int temp3 = 500;
			WriteTagLong("FCE_SET.L2MOD41", ++temp3 % 2000);
			WriteTagLong("FCE_SET.L2MOD42", ++temp3 % 2000);
			WriteTagLong("FCE_SET.L2MOD43", ++temp3 % 2000);
			WriteTagLong("FCE_SET.L2MOD44", ++temp3 % 2000);


			break;

		}
		case 1003:
		{
			//ALARM(AL_INFO, 1002, true, s("SaveToTBPRODUCT"));
			SaveToTBPRODUCT(dba);
			break;
			//ALARM(AL_INFO, 1002, true, s("88888888888888888"));
		}
		case 1004:
		{
			//ALARM(AL_INFO, 1002, true, s("SaveTempHisCurve"));
			updateDischargeSequence(dba);
			break;
			//ALARM(AL_INFO, 1002, true, s("88888888888888888"));
		}
		}

	}
	catch (_com_error& e)
	{
		ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));
		//  exit(0);
		// abort();

	}
}



//开始接收事件
void HTKMsgLooper::Dispatcher(const Message& RecvMsg)
{
	FormatString	s;
	const char* sql, * sql1;
	_CommandPtr		cmd, cmd1;
	_RecordsetPtr	rs, rs1;
	Database	dba("dba.udl");

	int i = 0;
	try
	{
		switch (RecvMsg.Id())
		{
		case EVENT_SLAB_WIDMEAS:   //钢坯测长开始
		{
			break;
		}
		case EVENT_SLAB_LOCATION:   //钢坯定位完成
		{
			ALARM(AL_INFO, 1002, true, "检测到定位有钢信号");
			int FceNo = 0;
			int FceRow = 0;
			char SLAB_ID[20];
			FceNo = RecvMsg.Param(RecvMsg.LONG1);
			Sleep(300);
			ReadTagString(s("FCE%d.DQ.Position_Slab", FceNo), SLAB_ID, sizeof(SLAB_ID));
			CSPLITSTR::trim_r(SLAB_ID);
			CSPLITSTR::TrimErrStr(SLAB_ID);
			//FceRow = RecvMsg.Param(RecvMsg.LONG2);
			SlabPosition(dba, SLAB_ID, FceNo, 12);
			break;
		}
		//数据装炉事件
		case EVENT_DATA_CHARGE:   //数据装炉
		{
			/*char SLAB_ID[20];
			int FceNo = 0;
			int FceRow = 0;
			FceNo = RecvMsg.Param(RecvMsg.LONG1);
			FceRow = RecvMsg.Param(RecvMsg.LONG2);
			strcpy(SLAB_ID, RecvMsg.Param(RecvMsg.STR1));
			DataCharge(dba, SLAB_ID, FceNo, FceRow);*/
			break;
		}

		case EVENT_CHARGE_COMPLETE:
		{
			ALARM(AL_INFO, 1002, true, "收到装钢机动作电文");
			int fceNo = RecvMsg.Param(RecvMsg.LONG1);
			int type = RecvMsg.Param(RecvMsg.LONG2);
			if (1 == type) {
				ALARM(AL_INFO, 1002, "装炉事件");
				SlabCharge(dba, fceNo);
			}
			else if (2 == type) {
				ALARM(AL_INFO, 1002, "退料事件");
			}

			//int FceNo = RecvMsg.Param(RecvMsg.LONG1);
			//int FB = RecvMsg.Param(RecvMsg.LONG2);
			//if (FB == 1)
			//{
			//	char	Charge_LastTime[32];
			//	ReadTagString(s("ChargeTime%d", FceNo), Charge_LastTime, sizeof(Charge_LastTime));
			//	TimeStamp  LastChargeTime(Charge_LastTime);
			//	float dT_Dis;
			//	TimeStamp t;
			//	__int64 T_NextChargeTime;
			//	T_NextChargeTime = t.Now();
			//	dT_Dis = t - LastChargeTime;
			//	if (dT_Dis > 5)
			//	{
			//		ALARM(AL_INFO, 1002, true, s("执行%d号炉装钢操作", FceNo));
			//		char temp[4] = { "AAA"};
			//		SlabCharge(dba, FceNo, 12, temp);
			//	}
			//}
			////装炉回退
			//else if(FB == 2)
			//{
			//	FceNo = RecvMsg.Param(RecvMsg.LONG1);
			//	SlabChargeBack(dba, FceNo);
			//};
			break;
		}
		//出钢事件
		case EVENT_DISCHARGE_COMPLETE:
		{
			ALARM(AL_INFO, 1002, true, "收到出钢动作电文");
			int FceNo = RecvMsg.Param(RecvMsg.LONG1);
			int FB = RecvMsg.Param(RecvMsg.LONG2);
			//FceRow = ReadTagLong(s("EVENT_DISCHARGE_TEST"));
			WriteTagLong("LastDisChargeFceNo", FceNo);
			if (FB == 1)
			{
				char	DisCharge_LastTime[32];
				ReadTagString(s("DisChargeTime%d", FceNo), DisCharge_LastTime, sizeof(DisCharge_LastTime));
				TimeStamp  LastDisChargeTime(DisCharge_LastTime);
				float dT_Dis;
				TimeStamp t;
				__int64 T_NextDisChargeTime;
				T_NextDisChargeTime = t.Now();
				dT_Dis = t - LastDisChargeTime;
				if (dT_Dis > 5)
				{
					ALARM(AL_INFO, 1002, true, s("执行%d号炉出钢操作", FceNo));
					char temp[4] = { "AAA" };
					SlabDischarge(dba, FceNo, temp);
				}
				else
				{
					ALARM(AL_INFO, 1002, true, s("短时间内多次收到%d号炉出钢动作，判断误信号", FceNo));
				}
			}
			else if (FB == 2)
			{
				char SlabNo[4] = { "AAA" };
				SlabDisChargeBack(dba, SlabNo);
			}
			WriteTagLong("Last_Dis_Furnace", FceNo);
			WriteTagLong("Dis_Furnace", FceNo);
			WriteTagLong("FceDischarge_Finished", 0);
			break;
		}

		//炉内步进信号
		case EVENT_WALKBEAM_COMPLETE:
		{
			int FceNo = RecvMsg.Param(RecvMsg.LONG1);
			int FB = RecvMsg.Param(RecvMsg.LONG2);
			int FG = RecvMsg.Param(RecvMsg.LONG3);
			ALARM(AL_INFO, 1234, s("%d炉内步进信号，方向=%d  步骤=%d", FceNo, FB, FG));
			if (FceNo > 0)
			{
				float Dis = 0;
				if (FB == 1 && (FG == 2 || FG == 3))
				{
					Dis = ReadTagLong(s("FCE%d.DQ.DistanceF", FceNo));
					if (Dis == 0) Dis = ReadTagLong(s("FCE_WalkDistance", FceNo));
					SlabWalk(dba, FceNo, Dis);
				}
				if (FB == 2 && (FG == 2 || FG == 3))
				{
					Dis = ReadTagLong(s("FCE%d.DQ.DistanceB", FceNo));
					if (Dis == 0) Dis = ReadTagLong(s("FCE_WalkDistance", FceNo));
					SlabWalk(dba, FceNo, -Dis);
				}


			}
			break;
		}

		case EVENT_FORCE_CHARGE:
		{
			int FceNo = RecvMsg.Param(RecvMsg.LONG1);
			SetChargeOrder(FceNo);
			break;
		}
		case EVENT_FORCE_DISCHARGE:
		{
			int FceNo = RecvMsg.Param(RecvMsg.LONG1);
			SetDisChargeOrder(FceNo);
			break;
		}
		case EVENT_SLAB_REJECT:
		{
			char SLAB_ID[20];
			strcpy(SLAB_ID, RecvMsg.Param(RecvMsg.STR1));
			SlabReject(dba, SLAB_ID);
			break;
		}
		case EVENT_HMI_REQUEST:   //装出炉修正
		{
			char			Ticket[128];
			long			MsgId;
			long			pn;
			memset(Ticket, 0x00, sizeof(Ticket));
			RecvMsg.GetParam("MsgId", (long&)MsgId);
			RecvMsg.GetParam("Ticket", Ticket, sizeof(Ticket));
			RecvMsg.GetParam("ParamNum", (long&)pn);
			Records         p1 = TagCenter.FetchMsg(Ticket, "p1");

			switch (MsgId)
			{
			case 1810:
			{
				char SLAB_ID[20];
				ALARM(AL_INFO, 1004, "收到页面出钢设定请求");
				sprintf(SLAB_ID, "%s", (const char*)(FormatString)(p1[0]["SLAB_ID"]));
				//int FceNo = (int)p1[0]["FCENO"];
				//int FceRow = (int)p1[0]["FCEROW"];
				SetDisChargeOrder(dba, SLAB_ID);
				break;
			}
			//手动装炉
			case 1811:
			{
				ALARM(AL_INFO, 1004, "收到页面装炉请求");
				char SLAB_ID[20];
				char ChargeTime[24];
				int  FceNo = 0;
				int FceRow = 0;
				sprintf(SLAB_ID, "%s", (const char*)(FormatString)(p1[0]["SLAB_ID"]));
				FceNo = (int)p1[0]["FCENO"];
				FceRow = (int)p1[0]["FCEROW"];
				SlabCharge(dba, FceNo, FceRow, SLAB_ID);
				//WriteTagLong(s("FCE%d.DQ.Charge", FceNo), 1);
				//Sleep(200);
				//WriteTagLong(s("FCE%d.DQ.Charge", FceNo), 0);
				break;
			}
			//手动出炉
			case 1813:
			{
				char SLAB_ID[20];
				ALARM(AL_INFO, 1004, "收到页面出炉请求");
				int FceNo = (int)p1[0]["FCENO"];
				int FceRow = (int)p1[0]["FCEROW"];
				sprintf(SLAB_ID, "%s", (const char*)(FormatString)(p1[0]["SLAB_ID"]));

				ALARM(AL_INFO, 1002, true, s("收到%d号炉,板坯号%s,%d出钢机动作电文", FceNo, SLAB_ID, FceRow));
				//出炉完成，发送出炉实绩。
				SlabDischarge(dba, FceNo, SLAB_ID);
				break;
			}
			//页面装炉取消
			case 1812:
			{
				int FceNo = (int)p1[0]["FCENO"];
				ALARM(AL_INFO, 1002, true, s("收到页面装炉取消 %d", FceNo));

				//装炉返回
				SlabChargeBack(dba, FceNo);
				break;
			}
			//页面出炉取消
			case 1814:
			{
				char SLAB_ID[20];
				sprintf(SLAB_ID, "%s", (const char*)(FormatString)(p1[0]["SLAB_ID"]));

				ALARM(AL_INFO, 1002, true, s("收到页面出炉取消 %s", SLAB_ID));
				//出炉返回

				SlabDisChargeBack(dba, SLAB_ID);
				break;
			}
			//页面吊销
			case 1823:
			{
				char SLAB_ID[20];
				sprintf(SLAB_ID, "%s", (const char*)(FormatString)(p1[0]["SLAB_ID"]));

				ALARM(AL_INFO, 1002, true, s("收到页面出炉取消 %s", SLAB_ID));
				//出炉返回

				SlabRejectHMI(dba, SLAB_ID);
				break;
			}
			default:
			{
				break;
			}

			}
			break;

		}
		default:
		{
			ALARM(AL_ERROR, 1002, "收到未知消息, 消息号:%d.", RecvMsg.Id());
			break;
		}
		}
	}
	catch (_com_error& e)
	{
		ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));


	}

}
void HTKMsgLooper::Set_FceHeadSlab_Info(Database& dba, int Fce, int Status)
{
	FormatString	s;
	const char* sql, * sql1;
	_CommandPtr		cmd, cmd1;
	_RecordsetPtr	rs, rs1;


	char SLAB_ID1[30];
	char SLAB_ID2[30];
	char SLAB_ID3[30];

	char SLAB_ID1_[30];
	char SLAB_ID2_[30];
	char SLAB_ID3_[30];

	char SLAB_NO[30];
	char SLAB_NO_[30];
	int maxYpos = 98000;
	int FceRow = 0;
	int SLAB_WID[] = { 0,0,0,0 };
	int SLAB_THK[] = { 0,0,0,0 };
	int SLAB_LEN[] = { 0,0,0,0 };
	int SLAB_POSX[] = { 0,0,0,0 };
	int SLAB_POSY[] = { 0,0,0,0 };
	int SLAB_TEMP[] = { 0,0,0,0 };
	int AllowDis[] = { 0,0,0,0 };

	memset(SLAB_ID1, 0x00, sizeof(SLAB_ID1));
	memset(SLAB_ID2, 0x00, sizeof(SLAB_ID2));
	memset(SLAB_ID3, 0x00, sizeof(SLAB_ID3));
	memset(SLAB_ID1_, 0x00, sizeof(SLAB_ID1_));
	memset(SLAB_ID2_, 0x00, sizeof(SLAB_ID2_));
	memset(SLAB_ID3_, 0x00, sizeof(SLAB_ID3_));

	memset(SLAB_NO, 0x00, sizeof(SLAB_NO));
	memset(SLAB_NO_, 0x00, sizeof(SLAB_NO));
	sprintf(SLAB_NO, "%s", "");
	CSPLITSTR::PadRightBlank(20, SLAB_NO);
	sprintf(SLAB_NO_, "%s", "");
	CSPLITSTR::PadRightBlank(10, SLAB_NO_);

	sprintf(SLAB_ID1, "%s", SLAB_NO);
	sprintf(SLAB_ID2, "%s", SLAB_NO);
	sprintf(SLAB_ID3, "%s", SLAB_NO);
	sprintf(SLAB_ID1_, "%s", SLAB_NO_);
	sprintf(SLAB_ID2_, "%s", SLAB_NO_);
	sprintf(SLAB_ID3_, "%s", SLAB_NO_);

	sql = s("SELECT max(YPOS) as YPOS，max(YPOS-SLAB_WID) as EPOS  FROM TRACK_MATERIAL WHERE FCENO=%d AND ZONE_CODE=4000", Fce);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	maxYpos = 0;
	int EPOS = 0;
	while (!rs->adoEOF)
	{
		maxYpos = (int)rs->GetCollect("YPOS");
		EPOS = (int)rs->GetCollect("EPOS");
		break;
	}


	int Discharge_Min_Pos = 46500 - 1000;
	Discharge_Min_Pos = ReadTagLong(s("Discharge_Min_Pos%d", Fce));

	if (maxYpos >= Discharge_Min_Pos - 1800)  //头部到达最远出钢位
	{
		sql = s("select *  from  TRACK_MATERIAL where FCENO=%d and zone_code=4000 and YPOS-SLAB_WID>=%d order by YPOS desc", Fce, EPOS - 900);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		rs = cmd->Execute(NULL, 0, adCmdText);
		int i = 0;
		while (!rs->adoEOF)
		{
			if (Fce == 4)
			{
				if (i >= 3) break;
			}
			else
			{
				if (i >= 2) break;
			}

			FceRow = (int)rs->Collect["FCEROW"];
			if (FceRow == 1 || FceRow == 12)
			{
				//strcpy(SLAB_ID[1], (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));				
				//sprintf(SLAB_ID[1], "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));

				//memset(SLAB_NO, 0x00, sizeof(SLAB_NO));
				//memset(SLAB_ID1, 0x00, sizeof(SLAB_ID1));
				sprintf(SLAB_NO, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				CSPLITSTR::PadRightBlank(20, SLAB_NO);
				//sprintf(SLAB_ID1, "%s", SLAB_NO);
				strcpy(SLAB_ID1, SLAB_NO);

				sprintf(SLAB_NO_, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				CSPLITSTR::PadRightBlank(10, SLAB_NO_);
				sprintf(SLAB_ID1_, "%s", SLAB_NO_);


				SLAB_WID[1] = (int)rs->Collect["SLAB_WID"];
				SLAB_THK[1] = (int)rs->Collect["SLAB_THK"];
				SLAB_LEN[1] = (int)rs->Collect["SLAB_LEN"];
				SLAB_POSX[1] = (int)rs->Collect["XPOS"];
				SLAB_POSY[1] = (int)rs->Collect["YPOS"];
				SLAB_TEMP[1] = (int)rs->Collect["TEMP_AV"];
				AllowDis[1] = 1;

			}
			if (FceRow == 2 || FceRow == 12 || FceRow == 23)
			{
				//strcpy(SLAB_ID[2], (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				//sprintf(SLAB_ID[2], "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				//memset(SLAB_NO, 0x00, sizeof(SLAB_NO));
				//memset(SLAB_ID2, 0x00, sizeof(SLAB_ID2));
				sprintf(SLAB_NO, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				CSPLITSTR::PadRightBlank(20, SLAB_NO);
				sprintf(SLAB_ID2, "%s", SLAB_NO);


				sprintf(SLAB_NO_, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				CSPLITSTR::PadRightBlank(10, SLAB_NO_);
				sprintf(SLAB_ID2_, "%s", SLAB_NO_);


				SLAB_WID[2] = (int)rs->Collect["SLAB_WID"];
				SLAB_THK[2] = (int)rs->Collect["SLAB_THK"];
				SLAB_LEN[2] = (int)rs->Collect["SLAB_LEN"];
				SLAB_POSX[2] = (int)rs->Collect["XPOS"];
				SLAB_POSY[2] = (int)rs->Collect["YPOS"];
				SLAB_TEMP[2] = (int)rs->Collect["TEMP_AV"];
				AllowDis[2] = 1;
			}
			if (FceRow == 3 || FceRow == 13 || FceRow == 23)
			{
				//strcpy(SLAB_ID[3], (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				//sprintf(SLAB_ID[3], "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				//memset(SLAB_NO, 0x00, sizeof(SLAB_NO));
				//memset(SLAB_ID3, 0x00, sizeof(SLAB_ID3));
				sprintf(SLAB_NO, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				CSPLITSTR::PadRightBlank(20, SLAB_NO);
				sprintf(SLAB_ID3, "%s", SLAB_NO);


				sprintf(SLAB_NO_, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
				CSPLITSTR::PadRightBlank(10, SLAB_NO_);
				sprintf(SLAB_ID3_, "%s", SLAB_NO_);


				SLAB_WID[3] = (int)rs->Collect["SLAB_WID"];
				SLAB_THK[3] = (int)rs->Collect["SLAB_THK"];
				SLAB_LEN[3] = (int)rs->Collect["SLAB_LEN"];
				SLAB_POSX[3] = (int)rs->Collect["XPOS"];
				SLAB_POSY[3] = (int)rs->Collect["YPOS"];
				SLAB_TEMP[3] = (int)rs->Collect["TEMP_AV"];
				AllowDis[3] = 1;
			}
			i++;
			rs->MoveNext();
		}
	}

	for (int j = 1; j < 4; j++)
	{
		if (j == 1) 		WriteTagString(s("F%d_HEADSLABINFO.SlabID%d", Fce, j), SLAB_ID1);
		if (j == 2) 		WriteTagString(s("F%d_HEADSLABINFO.SlabID%d", Fce, j), SLAB_ID2);
		if (j == 3) 		WriteTagString(s("F%d_HEADSLABINFO.SlabID%d", Fce, j), SLAB_ID3);

		WriteTagDouble(s("F%d_HEADSLABINFO.SlabPosX%d", Fce, j), SLAB_POSX[j]);
		WriteTagDouble(s("F%d_HEADSLABINFO.SlabPosY%d", Fce, j), SLAB_POSY[j]);
		WriteTagDouble(s("F%d_HEADSLABINFO.SlabTemp%d", Fce, j), SLAB_TEMP[j]);
		if (Status == 0)
		{
			WriteTagDouble(s("F%d_HEADSLABINFO.SlabWidth%d", Fce, j), SLAB_WID[j]);
		}
		else
		{
			if (SLAB_WID[j] > 0) WriteTagDouble(s("F%d_HEADSLABINFO.SlabWidth%d", Fce, j), SLAB_WID[j]);
		}

		WriteTagDouble(s("F%d_HEADSLABINFO.SlabThick%d", Fce, j), SLAB_THK[j]);
		WriteTagDouble(s("F%d_HEADSLABINFO.SlabLength%d", Fce, j), SLAB_LEN[j]);

		WriteTagDouble(s("F%d_HEADSLABINFO.allowFlag%d", Fce, j), AllowDis[j]);
		if (j == 1)
		{
			CSPLITSTR::trim_r(SLAB_ID1_);
			WriteTagString(s("FCE%d_DATA.PID%d", Fce, j), SLAB_ID1_);
		}
		if (j == 2)
		{
			CSPLITSTR::trim_r(SLAB_ID2_);
			WriteTagString(s("FCE%d_DATA.PID%d", Fce, j), SLAB_ID2_);
		}
		if (j == 3)
		{
			CSPLITSTR::trim_r(SLAB_ID3_);
			WriteTagString(s("FCE%d_DATA.PID%d", Fce, j), SLAB_ID3_);
		}
		if (Status == 0)
		{
			if (SLAB_WID[1] + SLAB_WID[2] + SLAB_WID[3] > 0)  WriteTagDouble(s("FCE%d_DATA.Furnace_Path%d_Width", Fce, j), SLAB_WID[j]);
		}
		else
		{
			if (SLAB_WID[j] > 0) WriteTagDouble(s("FCE%d_DATA.Furnace_Path%d_Width", Fce, j), SLAB_WID[j]);
		}

	}
	int Flag = ReadTagLong(s("F%d_HEADSLABINFO.Counter", Fce));
	Flag = Flag + 1;
	if (Flag > 9999) Flag = 1;
	WriteTagLong(s("F%d_HEADSLABINFO.Counter", Fce), Flag);



}



void HTKMsgLooper::Receive_PDI(Database& dba)
{
	try
	{
		FormatString	s;
		const char* sql, * sql1;
		_CommandPtr		cmd, cmd1;
		_RecordsetPtr	rs, rs1;
		sql = s("P_RECEIVE_PDI");
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->CommandType = adCmdStoredProc;
		cmd->Execute(NULL, 0, adCmdStoredProc);
	}
	catch (const std::exception&)
	{
		ALARM(AL_INFO, 1004, true, "接受生产计划信息失败");
	}
}


//数据装炉，发送至mes和tmk
void HTKMsgLooper::SlabCharge(Database& dba, int FceNo, int FceRow, char* SlabNo)
{
	//try
	//{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString	s;
	const char* sql;
	const char* sql1;
	const char* sql2;
	const char* sql4;
	_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_CommandPtr		cmd2;
	_CommandPtr		cmd4;
	_RecordsetPtr	rs;
	_RecordsetPtr rs1;
	_RecordsetPtr rs2;
	_RecordsetPtr rs4;
	int cnt = -1;
	int SlabWid = ReadTagDouble(s("FCE%d.DQ.ChargeSlabWid", FceNo));
	char SLAB_ID[20];
	int ChargePos = ReadTagDouble(s("FCE%d.DQ.ChargePos", FceNo));
	if (SlabWid < 500) SlabWid = 1000;
	TimeStamp			TNow;
	TNow.Now();
	sprintf(SLAB_ID, "%s", TNow.ToShortString(false));

	sql = s("SELECT *  FROM TRACK_MATERIAL WHERE FCENO=%d AND ZONE_CODE=3000 order by LOAD_TIME asc", FceNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	int Status = 0;
	while (!rs->adoEOF)
	{
		SlabWid = (int)rs->GetCollect("SLAB_WID");
		strcpy(SLAB_ID, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		Status = 1;
		break;
	}
	if (Status == 0)
	{
		ALARM(AL_INFO, 1002, true, s("炉前没有核对钢坯，不操作 ", SLAB_ID, FceNo));
		return;
	}
	int  YPOS_END = 44000;
	// 查找1分钟之前入炉的钢坯，前一次装钢，YPOS为钢坯前沿（近出炉侧）位置
	sql = s("SELECT nvl(min(YPOS-SLAB_WID),44000) as YPOS_END  FROM TRACK_MATERIAL WHERE FCENO=%d AND ZONE_CODE=4000  order by charge_time asc", FceNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	while (!rs->adoEOF)
	{
		YPOS_END = (int)rs->GetCollect("YPOS_END");
		break;
	}

	//记录位置为板坯前沿；
	ChargePos = ChargePos + SlabWid;

	// 新板坯叠前一块钢坯
	if (ChargePos > YPOS_END - 50)
	{
		int dPos = ChargePos + 50 - YPOS_END;  //修正量


		sql = s("SELECT YPOS,YPOS-SLAB_WID as EPOS FROM TRACK_MATERIAL WHERE FCENO=%d AND ZONE_CODE=4000 and charge_time<sysdate-1/24/60 order by EPOS asc,YPOS asc", FceNo);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		rs = cmd->Execute(NULL, 0, adCmdText);
		int Pos0 = 0;
		int EPOS0 = 0;
		int vPOS = 0;
		int vEPOS = 0;
		int AS = 0;
		while (!rs->adoEOF)
		{
			vPOS = (int)rs->GetCollect("YPOS");
			vEPOS = (int)rs->GetCollect("EPOS");
			if (Pos0 + dPos <= vEPOS && Pos0 != 0)
			{
				sql1 = s("update TRACK_MATERIAL set YPOS=YPOS+%d WHERE FCENO=%d AND ZONE_CODE=4000 and YPOS<%d and YPOS-SLAB_WID>=%d", dPos, FceNo, vPOS, YPOS_END);
				cmd1 = dba.CreateCommand();
				cmd1->CommandText = (_bstr_t)sql1;
				cmd1->Execute(NULL, 0, adCmdText);
				AS = AS + 1;
				break;
			}
			Pos0 = vPOS;
			EPOS0 = vEPOS;
			rs->MoveNext();
		}

		if (AS == 0)
		{
			ChargePos = YPOS_END - 50;
			/*ChargePos = 1000;*/
		}
	}


	char SLAB_IDtemp[4] = { "AAA" };
	char _TRACK_ID0[20] = { "###" };
	if (strcmp(SlabNo, SLAB_IDtemp) == 0)   //自动
	{
		sql4 = s("select *  from TRACK_MATERIAL where SLAB_ID='%s'", SLAB_ID);
	}
	else
	{
		//手动装钢
		sql4 = s("select * from TRACK_MATERIAL where SLAB_ID='%s'", SlabNo);
		strcpy(SLAB_ID, SlabNo);

	}
	cmd4 = dba.CreateCommand();
	cmd4->CommandText = (_bstr_t)sql4;
	rs4 = cmd4->Execute(NULL, 0, adCmdText);
	cnt = rs4->GetRecordCount();
	if (cnt <= 0)
	{
		int SLAB_WIDTH = ReadTagDouble(s("FCE%d.DQ.ChargeSlabWid", FceNo));
		SLAB_WIDTH = max(500, SLAB_WIDTH);
		sql1 = s("Insert into TRACK_MATERIAL(FCENO, FCEROW,YPOS,SLAB_ID,PLAN_ID,ZONE_CODE,CHARGE_TIME,SLAB_WID) Values(%d,%d,%d,'%s','%s',4000,sysdate,%d)",
			FceNo, FceRow, ChargePos, SLAB_ID, SLAB_ID, SLAB_WIDTH);
		cmd1 = dba.CreateCommand();
		cmd1->CommandText = (_bstr_t)sql1;
		cmd1->Execute(NULL, 0, adCmdText);
	}
	else
	{

		while (!rs4->adoEOF)
		{
			strcpy(_TRACK_ID0, (const char*)(_bstr_t)(rs4->GetCollect("TRACK_ID")));
			break;
		}
		sql1 = s("update TRACK_MATERIAL set ZONE_CODE=4000,FCENO=%d,FCEROW=%d,YPOS=%d,CHARGE_TIME=sysdate where SLAB_ID='%s'", FceNo, FceRow, ChargePos, SLAB_ID);
		cmd1 = dba.CreateCommand();
		cmd1->CommandText = (_bstr_t)sql1;
		cmd1->Execute(NULL, 0, adCmdText);
	}

	char				sTemp[250];
	sql = s("select a.*,to_number(SEQNO) as SCHEDULE_SEQ from SB_L3_PDI a where a.SLAB_NO='%s' order by MESSAGE_DATE desc,TIME desc", SLAB_ID);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	while (!rs->adoEOF)
	{
		char _TRACK_ID[20];
		char _PLAN_ID[20];
		char _STEELGRADE[20];
		char _CUSTOMERSTEELGRADE[20];
		char _INTERNALSTEELGRADECODE[20];
		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("PLANNING_COIL_ID")));
		CSPLITSTR::trim_r(sTemp);
		sprintf(_TRACK_ID, "%s", sTemp);
		if (strlen(_TRACK_ID0) > 5)   //有核对
		{
			sprintf(_TRACK_ID, "%s", _TRACK_ID0);
		}

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("L3_PRODUCTION_PLAN_NO")));
		CSPLITSTR::trim_r(sTemp);
		sprintf(_PLAN_ID, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("STEEL_GRADE_CODE")));
		CSPLITSTR::trim_r(sTemp);
		sprintf(_STEELGRADE, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("CUSTOMER_STEEL_GRADECODE")));
		CSPLITSTR::trim_r(sTemp);
		sprintf(_CUSTOMERSTEELGRADE, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("INTERNAL_STEEL_GRADE_CODE")));
		CSPLITSTR::trim_r(sTemp);
		sprintf(_INTERNALSTEELGRADECODE, "%s", sTemp);

		int COIL_WID = (int)rs->GetCollect("WIDTH_TARGET");
		int COIL_THK = (float)rs->GetCollect("THICKNESS_TARGET");
		int SCHEDULE_SEQ = (int)rs->GetCollect("SCHEDULE_SEQ");

		sql2 = s("update TRACK_MATERIAL set TRACK_ID='%s',PLAN_ID='%s',STEELGRADE='%s',CUSTOMERSTEELGRADE='%s',INTERNALSTEELGRADECODE='%s',COIL_WID=%d,COIL_THK=%d,SCHEDULE_SEQ=%d where SLAB_ID='%s'", _TRACK_ID, _PLAN_ID, _STEELGRADE, _CUSTOMERSTEELGRADE, _INTERNALSTEELGRADECODE, COIL_WID, COIL_THK, SCHEDULE_SEQ, SLAB_ID);
		cmd2 = dba.CreateCommand();
		cmd2->CommandText = (_bstr_t)sql2;
		cmd2->Execute(NULL, 0, adCmdText);

		sql = s("update SB_L3_PDI set RET_CODE='E' where trim(SLAB_NO) = '%s'", SLAB_ID);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
		break;
	}
	WriteTagString(s("CHARGE_ROLL_SlabNo%d", FceNo), "");
	ALARM(AL_INFO, 1002, true, s("钢坯%s入炉:炉号=%d ", SLAB_ID, FceNo));

	Message msg;
	ME003 ReplyMes;
	//_CommandPtr		cmd;
	//_bstr_t     sql = "";

	char				sTemp_1[20];
	//TimeStamp			TNow;
	char temp[200];
	char temp1[10];
	char temp2[10];
	char temp3[10];
	char temp4[10];
	int temp_1;
	TNow.Now();

	sql = s("SELECT * FROM TRACK_MATERIAL WHERE SLAB_ID ='%s'", SLAB_ID);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	while (!rs->adoEOF)
	{
		memset(sTemp, 0x00, sizeof(sTemp));
		CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes), NULL, 4, sTemp);
		sprintf(ReplyMes.Msg_Length, "%s", sTemp);

		sprintf(sTemp, "%s", "JRME003");
		CSPLITSTR::PadRightBlank(7, sTemp);
		sprintf(ReplyMes.Message_ID, "%s", sTemp);



		sprintf(ReplyMes.Message_Date, "%s", s("%04d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
		sprintf(ReplyMes.Time, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
		sprintf(ReplyMes.Sender, "%s", "JR");
		sprintf(ReplyMes.Receiver, "%s", "ME");

		//sprintf(, "%c", "C");
		ReplyMes.Ret_Code = 'C';

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.L3_production_plan_No, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("TRACK_ID")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.Coil_No, "%s", sTemp);


		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.Slab_No, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("STEELGRADE")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.Steel_grade_code, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("CUSTOMERSTEELGRADE")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.Customer_Steel_gradecode, "%s", sTemp);


		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("INTERNALSTEELGRADECODE")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.Internal_Steel_grade_code, "%s", sTemp);

		sprintf(ReplyMes.IN_FURNACE_TIME, "%s", s("%04d%02d%02d%02d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day(), TNow.Hour(), TNow.Minute(), TNow.Second()));

		memset(sTemp, 0x00, sizeof(sTemp));
		ReadTagString("SHIFT_GROUP", sTemp, sizeof(sTemp));
		CSPLITSTR::PadRightBlank(1, sTemp);
		//sprintf(ReplyMes.IN_FURNACE_SHIFT_NO, "%c", sTemp);
		ReplyMes.IN_FURNACE_SHIFT_NO = sTemp[0];


		memset(sTemp_1, 0x00, sizeof(sTemp_1));
		sprintf(sTemp_1, "%d", (int)(rs->GetCollect("CHARGETEMP")));
		temp_1 = atoi(sTemp_1);

		CSPLITSTR::AddLeftZeroStr(temp_1, NULL, 10, sTemp_1);
		ALARM(AL_INFO, 1234, "sTemp_1:%s", sTemp_1);

		sprintf(ReplyMes.IN_FURNACE_TEMP, "%s", sTemp_1);



		memset(sTemp, 0x00, sizeof(sTemp));
		//sprintf(sTemp, "%d", (const char*)(_bstr_t)(rs->GetCollect("STEELGRADE")));
		sprintf(sTemp, "%s", (const char*)(_bstr_t)(rs->GetCollect("CUSTOMERSTEELGRADE")));
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(ReplyMes.SG_SIGN, "%s", sTemp);


		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%d", (int)rs->GetCollect("FCENO"));
		int temp = atoi(sTemp);
		CSPLITSTR::AddLeftZeroStr(temp, NULL, 2, sTemp);
		ALARM(AL_INFO, 1234, "sTemp:%s", sTemp);

		sprintf(ReplyMes.FceNo, "%s", sTemp);


		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "");
		CSPLITSTR::PadRightBlank(200, sTemp);
		sprintf(ReplyMes.REMARK, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "");
		CSPLITSTR::PadRightBlank(10, sTemp);
		sprintf(ReplyMes.REMARK1, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "");
		CSPLITSTR::PadRightBlank(10, sTemp);
		sprintf(ReplyMes.REMARK2, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "");
		CSPLITSTR::PadRightBlank(10, sTemp);
		sprintf(ReplyMes.REMARK3, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "");
		CSPLITSTR::PadRightBlank(10, sTemp);
		sprintf(ReplyMes.REMARK4, "%s", sTemp);

		ReplyMes.Ending_Flag = 0x0a;

		break;

	}
	ALARM(AL_INFO, 1002, true, s("准备完数据装炉电文=%s，准备发送到MES", SLAB_ID));

	char			TelDataBuff[1024];
	memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
	strncpy(TelDataBuff, ReplyMes.Msg_Length, sizeof(ReplyMes));
	ALARM(AL_INFO, 1002, true, s("记录发送MES装炉电文日志=%s", TelDataBuff));

	if (ReadTagLong("IsSendToMes") == 1)
	{
		ALARM(AL_INFO, 1002, true, s("开始发送MES装炉电文"));
		msg.SetId(EVENT_DATA_CHARGE);
		msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
		msg.Send("MDS");

	}



	Message msg2;
	FH003 ReplyMes2;

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "FH003");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes2.Message_ID, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.DateTime, "%s", s("%04d%02d%02d%02d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day(), TNow.Hour(), TNow.Minute(), TNow.Second()));

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes2), NULL, 4, sTemp);
	sprintf(ReplyMes2.Msg_Length, "%s", sTemp);



	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.ReseTime, "%s", sTemp);

	sprintf(ReplyMes2.Slab_No, "%s", ReplyMes.Slab_No);

	sprintf(ReplyMes2.Coil_No, "%s", ReplyMes.Coil_No);

	sprintf(ReplyMes2.FceNo, "%s", ReplyMes.FceNo);
	sprintf(ReplyMes2.FceRow, "%s", "01");

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(temp_1, NULL, 4, sTemp);
	sprintf(ReplyMes2.IN_FURNACE_TEMP, "%s", sTemp);

	sprintf(ReplyMes2.IN_FURNACE_TIME, "%s", ReplyMes.IN_FURNACE_TIME);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(30, sTemp);
	sprintf(ReplyMes2.Reserved, "%s", sTemp);

	ReplyMes2.Ending_Flag = 0x03;

	char			TelDataBuff2[1024];
	memset(TelDataBuff2, 0x00, sizeof(TelDataBuff2));
	strncpy(TelDataBuff2, ReplyMes2.Message_ID, sizeof(ReplyMes2));
	ALARM(AL_INFO, 1002, true, s("记录发送TMK装炉电文日志=%s", TelDataBuff2));

	if (ReadTagLong("IsSendTMK") == 1)
	{
		ALARM(AL_INFO, 1002, true, s("开始发送TMK装炉电文日志"));
		msg2.SetId(EVENT_CHARGE_COMPLETE);
		msg2.AddParam("TelData", &ReplyMes2, sizeof(ReplyMes2));
		msg2.Send("PDS");
	}

	WriteTagString(s("ChargeTime%d", FceNo), TNow.ToString(false));

	NextDisSlab_Tel(dba);

	//}
	//catch (_com_error & e)
	//{
		//ALARM(AL_INFO, 1002, true, s("钢坯入炉错误:炉号 %d 列号 %d，错误=%s", FceNo, FceRow, e.Description().operator char * ()));
	//}

}

/**
 * @brief 装炉事件处理函数
 * @param dba 数据库链接
 * @param FceNo 炉号
 */
void HTKMsgLooper::SlabCharge(Database& dba, int FceNo)
{
	//try
	//{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString s;
	_RecordsetPtr rs;
	char SLAB_ID[64];
	char STEELGRADE[64];

	int SLAB_WGT; // SLABWET
	int COIL_THK; // COILTHK
	int COIL_WID; // COILWID
	int COIL_WGT;

	int XPOS;

	int YPOS_END = 0;

	ReadTagString("HFML_CK.SlabNo", SLAB_ID, sizeof(SLAB_ID));
	ALARM(AL_INFO, 1002, true, s("装炉钢坯号=%s", SLAB_ID));
	int SLAB_THK = ReadTagLong("HFML_CK.SlabThk");
	int SLAB_WID = ReadTagLong("HFML_CK.SlabWid");
	int SLAB_LEN = ReadTagLong("HFML_CK.SlabLen");
	int ChargePos = ReadTagDouble("HFML_CK.ChargePos");
	//SLAB_WGT = ReadTagLong("HFML_CK.SlabWid");
	//int ret = ExecSQL(dba, rs, true, "select * from scc.TB_primarydata@ROLLINK where SLABNO='%s'", SLAB_ID);
	//// 如果执行成功
	//// 读取数据库中该板坯的信息
	//if (!ret) {
	//	ALARM(AL_INFO, 1002, true, s("数据库中找到板坯，钢坯号=%s", SLAB_ID));
	//	ret = SafeVal(rs, "SLABTHK", SLAB_THK, 0);
	//	// 如果读取变量成功
	//	if (ret) {
	//		ALARM(AL_ERROR, 1002, s("无法读取钢坯厚度信息，钢坯号=%s", SLAB_ID));
	//	}
	//	else {
	//		ALARM(AL_INFO, 1002, true, s("钢坯厚度=%d", SLAB_THK));
	//	}
	//	ret = SafeVal(rs, "SLABWID", SLAB_WID, 0);
	//	if (ret) {
	//		ALARM(AL_ERROR, 1002, s("无法读取钢坯宽度信息，钢坯号=%s", SLAB_ID));
	//	}
	//	else {
	//		ALARM(AL_INFO, 1002, true, s("钢坯宽度=%d", SLAB_WID));
	//	}

	//	ret = SafeVal(rs, "SLABLEN", SLAB_LEN, 0.0);
	//	if (ret) {
	//		ALARM(AL_ERROR, 1002, s("无法读取钢坯长度信息，钢坯号=%s", SLAB_ID));
	//	}
	//	else {
	//		ALARM(AL_INFO, 1002, true, s("钢坯长度=%d", SLAB_LEN));
	//	}
	//	ret = SafeVal(rs, "SLABWET", SLAB_WGT, 0.0);
	//	if (ret) {
	//		ALARM(AL_ERROR, 1002, s("无法读取钢坯重量信息，钢坯号=%s", SLAB_ID));
	//	}
	//	else {
	//		ALARM(AL_INFO, 1002, true, s("钢坯重量=%d", SLAB_WGT));
	//	}
	//	ret = SafeVal(rs, "COILTHK", COIL_THK, 0.0);
	//	if (ret) {
	//		ALARM(AL_ERROR, 1002, s("无法读取成品厚度信息，钢坯号=%s", SLAB_ID));
	//	}
	//	else {
	//		ALARM(AL_INFO, 1002, true, s("成品厚度=%d", COIL_THK));
	//	}
	//	ret = SafeVal(rs, "COILWID", COIL_WID, 0.0);
	//	if (ret) {
	//		ALARM(AL_ERROR, 1002, s("无法读取成品宽度信息，钢坯号=%s", SLAB_ID));
	//	}
	//	else {
	//		ALARM(AL_INFO, 1002, true, s("成品宽度=%d", COIL_WID));
	//	}
	//	//ret = ExecSQL(dba, rs, true, "Insert into FCE.TRACK_MATERIAL(FCENO, FCEROW, YPOS, SLAB_ID, PLAN_ID, ZONE_CODE, CHARGE_TIME, SLAB_THK, SLAB_WID, SLAB_LEN, SLAB_WGT,COIL_THK, COIL_WID) Values(1, 1, %d, '%s', '%s', 4000, sysdate, %d, %d, %d, %d, %d, %d)", 500, SLAB_ID, SLAB_ID, SLAB_THK, SLAB_WID, SLAB_LEN, SLAB_WGT, COIL_THK, COIL_WID);
	//	//if (!ret) {
	//	//	ALARM(AL_INFO, 1002, "装炉完成");
	//	//}
	//	//else {
	//	//	ALARM(AL_ERROR, 1002, "装炉失败");
	//	//}
	//}
	//else {
	//	ALARM(AL_ERROR, 1002, "未找到板坯");
	//}
	/**
	坯影跟踪，计算装炉位置
	*/
	// 查询离入炉口最近的距离
	int ret = ExecSQL(dba, rs, true, "SELECT NVL(MIN(YPOS-SLAB_WID),44000) AS ENDPOS FROM FCE.TRACK_MATERIAL WHERE FCENO=1 AND ZONE_CODE=4000 ORDER BY CHARGE_TIME ASC");
	if (!ret && !rs->adoEOF) {
		ret = SafeVal(rs, "ENDPOS", YPOS_END, 44000);
		if (ret) {
			ALARM(AL_WARNING, 1002, "无法读取入炉位置");
		}

		ALARM(AL_INFO, 1002, true, s("查询到入炉位置=%d", YPOS_END));

		ChargePos = ChargePos + SLAB_WID;
		// 新板坯叠前一块钢坯
		if (ChargePos > YPOS_END - 50)
		{
			int Pos0 = 0;
			int EPOS0 = 0;
			int vPOS = 0;
			int vEPOS = 0;
			int AS = 0;
			int dPos = ChargePos + 50 - YPOS_END;  //修正量
			ret = ExecSQL(dba, rs, true, "SELECT YPOS,YPOS-SLAB_WID as EPOS FROM TRACK_MATERIAL WHERE FCENO=1 AND ZONE_CODE=4000 and charge_time<sysdate-1/24/60 order by EPOS asc,YPOS asc");
			while (!rs->adoEOF)
			{

				vPOS = (int)rs->GetCollect("YPOS");
				vEPOS = (int)rs->GetCollect("EPOS");
				if (Pos0 + dPos <= vEPOS && Pos0 != 0)
				{
					ret = ExecSQL(dba, rs, true, "update TRACK_MATERIAL set YPOS=YPOS+%d WHERE FCENO=1 AND ZONE_CODE=4000 and YPOS<%d and YPOS-SLAB_WID>=%d", dPos, vPOS, YPOS_END);
					AS = AS + 1;
					break;
				}
				Pos0 = vPOS;
				EPOS0 = vEPOS;
				rs->MoveNext();
			}
			if (AS == 0)
			{
				ChargePos = YPOS_END - 50;
			}


		}

	}
	XPOS = ReadTagLong("HFML_CK.ChargePosX");
	ret = ExecSQL(dba, rs, true, "Insert into TRACK_MATERIAL(FCENO, XPOS,YPOS,SLAB_ID,PLAN_ID,ZONE_CODE,CHARGE_TIME,SLAB_WID, SLAB_THK, SLAB_LEN) Values(%d,%d,%d,'%s','%s',3000,sysdate,%d,%d,%d)", FceNo, XPOS, ChargePos, SLAB_ID, SLAB_ID, SLAB_WID, SLAB_THK, SLAB_LEN);
	if (!ret) {
		ALARM(AL_INFO, 1002, true, s("钢坯%s入炉成功:炉号=%d ", SLAB_ID, FceNo));
	}
	//else {
	//	ALARM(AL_ERROR, 1002, "无法查询到入炉位置, 可能炉内为空");
	//	return;
	//}



}


void HTKMsgLooper::SlabPosition(Database& dba, char* SlabNo, int FceNo, int FceRow)
{
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	int cnt = 0;
	int SLAB_WIDTH = ReadTagDouble(s("FCE%d.DQ.ChargeSlabWid", FceNo));
	SLAB_WIDTH = max(500, SLAB_WIDTH);
	WriteTagString(s("CHARGE_ROLL_SlabNo%d", FceNo), SlabNo);
	sql = s("select * from TRACK_MATERIAL where SLAB_ID='%s'", SlabNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	cnt = rs->GetRecordCount();
	if (cnt <= 0)
	{
		sql = s("Insert into TRACK_MATERIAL(FCENO, FCEROW,YPOS,SLAB_ID,PLAN_ID,ZONE_CODE,SLAB_WID) Values(%d,%d,%d,'%s','%s',3000,%d)",
			FceNo, FceRow, 0, SlabNo, SlabNo, SLAB_WIDTH);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
		return;
	}

	while (!rs->adoEOF)
	{
		sql = s("update TRACK_MATERIAL set ZONE_CODE=3000,FCENO=%d,FCEROW=%d,CHARGE_TIME=sysdate where SLAB_ID='%s'", FceNo, FceRow, SlabNo);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
		break;
	}

}

//数据装炉事件
void HTKMsgLooper::DataCharge(Database& dba, char* SlabNo, int FceNo, int FceRow)
{
	FormatString	s;
	Message msg;
	Tel_PHF204			ReplyMes;
	short   msgId = 0;
	short	telLength = 0;
	char	SLAB_ID[18];
	char	PLAN_ID[18];
	short	furNo = FceNo;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;

	sprintf(PLAN_ID, "%s", "plate_id");

	TimeStamp			TNow;
	char				sTemp[64];
	memset(&ReplyMes, 0x00, sizeof(ReplyMes));
	TNow.Now();
	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes), NULL, 4, sTemp);
	sprintf(ReplyMes.Msg_Length, "%s", sTemp);
	ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMes.Msg_Length));
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "JRME003");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes.Message_ID, "%s", sTemp);
	sprintf(ReplyMes.Message_Date, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
	sprintf(ReplyMes.Time, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
	sprintf(ReplyMes.Sender, "%s", "ME");
	sprintf(ReplyMes.Receiver, "%s", "JR");
	//sprintf(ReplyMes.FunctionCode, "%s", "D");

	//ReplyMes.msgId = msgId;
	//ReplyMes.telLength = sizeof(ReplyMes);

	//sql = s("select PLAN_ID,SLAB_ID from  TB_L3_PDI where SLAB_ID='%s'", SlabNo);
	sql = s("select PLAN_ID,SLAB_ID from  SB_L3_PDI where SLAB_ID='%s'", SlabNo);

	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, sql);
	while (!rs->adoEOF)
	{
		//sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
		sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLABID")));
		break;
	}
	sprintf(ReplyMes.Slab_No, "%s", SlabNo);
	ReplyMes.furnace_number = furNo;
	ReplyMes.Ending_Flag = 0x0a;

	ALARM(AL_INFO, 1002, true, s("准备完数据装炉电文=%s，准备发送到BXL2", SlabNo));
	msg.SetId(EVENT_DATA_CHARGE);
	msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
	msg.AddParam("SlabNo", SlabNo);
	msg.Send("MDS");




}


//回炉返回发给TMK 
void HTKMsgLooper::SlabChargeBack(Database& dba, int FceNo)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString	s;
	//const char*		sql;
	const char* sql1;
	//_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_RecordsetPtr	rs;

	ALARM(AL_INFO, 1002, s("收到装炉返回信号"));

	char SLAB_ID[30];
	char PLAN_ID[30];

	int FceRow = 0;
	sprintf(SLAB_ID, "%s", "*");
	sprintf(PLAN_ID, "%s", "*");
	sql1 = s("select FCENO,FCEROW,SLAB_ID,TRACK_ID from TRACK_MATERIAL where ZONE_CODE=4000 and FCENO=%d order by CHARGE_TIME desc", FceNo);
	cmd1 = dba.CreateCommand();
	cmd1->CommandText = (_bstr_t)sql1;
	rs = cmd1->Execute(NULL, 0, adCmdText);
	while (!rs->adoEOF)
	{
		sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("TRACK_ID")));
		FceNo = (int)rs->GetCollect("FCENO");
		FceRow = (int)rs->GetCollect("FCEROW");

		break;
	}

	sql1 = s("update TRACK_MATERIAL set ZONE_CODE=3000  where SLAB_ID='%s'", SLAB_ID);
	cmd1 = dba.CreateCommand();
	cmd1->CommandText = (_bstr_t)sql1;
	cmd1->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, s("装炉返回完成, 炉号=%d 组号=%d 钢板坯号=%s", FceNo, FceRow, SLAB_ID));

	WriteTagString(s("CHARGE_ROLL_SlabNo%d", FceNo), SLAB_ID);

	Message msg2;
	FH008 ReplyMes2;
	char sTemp[64];
	TimeStamp			TNow;
	TNow.Now();

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "FH008");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes2.Message_ID, "%s", sTemp);


	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.DateTime, "%s", sTemp);


	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes2), NULL, 4, sTemp);
	sprintf(ReplyMes2.Msg_Length, "%s", sTemp);


	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.ReseTime, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", SLAB_ID);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes2.Slab_No, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", PLAN_ID);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes2.Coil_No, "%s", sTemp);


	sprintf(ReplyMes2.FceNo, "0%d", FceNo);
	sprintf(ReplyMes2.FceRow, "%s", "01");


	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(30, sTemp);
	sprintf(ReplyMes2.Reserved, "%s", sTemp);

	ReplyMes2.Ending_Flag = 0x03;

	if (ReadTagLong("IsSendTMK") == 1)
	{
		msg2.SetId(EVENT_SLAB_RETURN_TABLE);
		msg2.AddParam("TelData", &ReplyMes2, sizeof(ReplyMes2));
		msg2.Send("PDS");
	}
	else
	{
		char			TelDataBuff[1024];
		memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
		strncpy(TelDataBuff, ReplyMes2.Message_ID, sizeof(ReplyMes2));
		ALARM(AL_INFO, 1002, true, s("发送TMK装炉返回电文=%s", TelDataBuff));
	}

	//NextDisSlab_Tel(dba);
}
void HTKMsgLooper::NextDisSlab_Tel(Database& dba)
{
	/**************************************************************发送下一出炉HF004*********************************************************************************************************/
	FormatString	s;
	Tel_FH004  SendHF;
	//const char*		sql;
	const char* sql3;
	_CommandPtr		cmd3;
	_RecordsetPtr	rs3;
	Message msg3;
	char SLAB_ID_1[30];
	char PLAN_ID_1[30];
	int FceNo_1 = 0;
	//int FceRow = 0;
	int TEMP_AV = 0;
	char sTemp[250];
	//char PLAN_ID[20];
	TimeStamp			TNow;
	TNow.Now();

	memset(&SendHF, 0x00, sizeof(SendHF));
	TNow.Now();

	ALARM(AL_INFO, 1002, false, "加热炉给出下一块出钢坯");
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "FH004");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(SendHF.Message_ID, "%s", sTemp);

	sprintf(SendHF.DateTime, "%s", s("%04d%02d%02d%02d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day(), TNow.Hour(), TNow.Minute(), TNow.Second()));

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(SendHF), NULL, 4, sTemp);
	sprintf(SendHF.Msg_Length, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(SendHF.Reserved, "%s", sTemp);

	//sql3 = s("select * from TRACK_MATERIAL");  //zl

	sql3 = s("select * from V_DISCHARGELIST_MILPREF_SEQ");

	cmd3 = dba.CreateCommand();
	cmd3->CommandText = (_bstr_t)sql3;
	rs3 = cmd3->Execute(NULL, 0, adCmdText);
	//ALARM(AL_INFO, 1002, false, "11111111111111111");
	while (!rs3->adoEOF)
	{
		int tmp = (int)rs3->GetCollect("INSEQ");
		//sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		//sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("TRACK_ID"))); //zl
		strcpy(SLAB_ID_1, (const char*)(_bstr_t)(rs3->GetCollect("SLAB_ID")));
		strcpy(PLAN_ID_1, (const char*)(_bstr_t)(rs3->GetCollect("TRACK_ID")));
		FceNo_1 = (int)rs3->GetCollect("FCENO");
		//FceRow = (int)rs->GetCollect("FCEROW");
		TEMP_AV = (int)rs3->GetCollect("TEMP_AV");
		//ALARM(AL_INFO, 1002, false, "22222222222222222222222222");

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", SLAB_ID_1);
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(SendHF.SlabID, "%s", sTemp);

		/*CSPLITSTR::PadRightBlank(20, SLAB_ID);
		sprintf(SendHF.SlabID, "%s", SLAB_ID);*/

		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", PLAN_ID_1);
		CSPLITSTR::PadRightBlank(20, sTemp);
		sprintf(SendHF.Coil_No, "%s", sTemp);

		/*CSPLITSTR::PadRightBlank(20, PLAN_ID);
		sprintf(SendHF.Coil_No, "%s", PLAN_ID);*/

		sprintf(SendHF.Furnace_No, "%02d", FceNo_1);
		sprintf(SendHF.Furnace_Row, "%02d", 1);
		//ALARM(AL_INFO, 1002, false, "33333333333333333333");
		memset(sTemp, 0x00, sizeof(sTemp));
		CSPLITSTR::AddLeftZeroStr(TEMP_AV, NULL, 4, sTemp);
		sprintf(SendHF.Slab_Calculated_Temperature, "%s", sTemp);

		memset(sTemp, 0x00, sizeof(sTemp));
		CSPLITSTR::PadRightBlank(30, sTemp);
		sprintf(SendHF.Reserved2, "%s", sTemp);

		SendHF.Ending_Flag = 0x03;
		ALARM(AL_INFO, 1002, false, s("给TMK准备下一钢坯信息%s完成", SLAB_ID_1));

		if (ReadTagLong("IsSendTMK") == 1)
		{
			ALARM(AL_INFO, 1002, true, s("准备完下一出炉钢坯信息，准备发送到TMK"));
			msg3.SetId(EVENT_MILL_PACING);
			msg3.AddParam("TelData", &SendHF, sizeof(SendHF));
			char			TelDataBuff[1024];
			memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
			strncpy(TelDataBuff, SendHF.Message_ID, sizeof(SendHF));
			ALARM(AL_INFO, 1002, true, s("下一出炉钢坯信息=%s", TelDataBuff));
			msg3.Send("PDS");
		}
		else
		{
			//ALARM(AL_INFO, 1002, false, "555555555555555555555");
			char			TelDataBuff[1024];
			memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
			strncpy(TelDataBuff, SendHF.Message_ID, sizeof(SendHF));
			ALARM(AL_INFO, 1002, true, s("下一出炉钢坯信息=%s", TelDataBuff));
		}
		break;
	}
}

//出炉返回发给TMK 
void HTKMsgLooper::SlabDisChargeBack(Database& dba, const char* SlabNo)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString	s;
	const char* sql;
	const char* sql1;
	_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_RecordsetPtr	rs, rs1;
	ALARM(AL_INFO, 1002, s("收到出炉返回信号"));

	char SLAB_ID[30];
	char PLAN_ID[30];
	int FceNo = 0;
	int FceRow = 0;
	sprintf(SLAB_ID, "%s", SlabNo);
	sprintf(PLAN_ID, "%s", "*");
	//自动出炉回退
	if (strcmp(SLAB_ID, "AAA") == 0)
	{
		sql1 = s("select FCENO,FCEROW,TRACK_ID,PLAN_ID from TRACK_MATERIAL where  ZONE_CODE=5000 order by DISCHARGE_TIME desc");

	}
	//手动出炉回退
	else
	{
		sql1 = s("select FCENO,FCEROW,SLAB_ID,TRACK_ID from TRACK_MATERIAL where SLAB_ID='%s'", SlabNo);

	}
	cmd1 = dba.CreateCommand();
	cmd1->CommandText = (_bstr_t)sql1;
	rs = cmd1->Execute(NULL, 0, adCmdText);
	while (!rs->adoEOF)
	{
		sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("TRACK_ID")));
		FceNo = (int)rs->GetCollect("FCENO");
		FceRow = (int)rs->GetCollect("FCEROW");

		break;
	}


	sql1 = s("update TRACK_MATERIAL set ZONE_CODE=4000 where SLAB_ID='%s'", SlabNo);
	cmd1 = dba.CreateCommand();
	cmd1->CommandText = (_bstr_t)sql1;
	cmd1->Execute(NULL, 0, adCmdText);

	sql = s("delete from TB_PRODUCT where SLAB_ID = '%s'", SlabNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);

	ALARM(AL_INFO, 1002, s("出炉返回完成,板坯号=%s", SlabNo));

	Message msg2;
	FH006 ReplyMes2;
	char sTemp[64];
	TimeStamp			TNow;
	TNow.Now();

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "FH006");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes2.Message_ID, "%s", sTemp);


	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.DateTime, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes2), NULL, 4, sTemp);
	sprintf(ReplyMes2.Msg_Length, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.ReseTime, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", SLAB_ID);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes2.Slab_No, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", PLAN_ID);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes2.Coil_No, "%s", sTemp);




	sprintf(ReplyMes2.FceNo, "0%d", FceNo);
	sprintf(ReplyMes2.FceRow, "%s", "01");


	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(30, sTemp);
	sprintf(ReplyMes2.Reserved, "%s", sTemp);

	ReplyMes2.Ending_Flag = 0x03;

	char			TelDataBuff[1024];
	memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
	strncpy(TelDataBuff, ReplyMes2.Message_ID, sizeof(ReplyMes2));
	ALARM(AL_INFO, 1002, true, s("记录发送MES心跳电文日志=%s", TelDataBuff));

	if (ReadTagLong("IsSendTMK") == 1)
	{
		msg2.SetId(EVENT_SLAB_RETURN_FURNACE);
		msg2.AddParam("TelData", &ReplyMes2, sizeof(ReplyMes2));
		msg2.Send("PDS");
	}
	else
	{
		char			TelDataBuff[1024];
		memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
		strncpy(TelDataBuff, ReplyMes2.Message_ID, sizeof(ReplyMes2));
		ALARM(AL_INFO, 1002, true, s("发送TMK出炉返回电文=%s", TelDataBuff));
	}

	//NextDisSlab_Tel(dba);
}

//炉内步进
void HTKMsgLooper::SlabWalk(Database& dba, int FceNo, int  Walk)
{
	if (Walk_Lock[FceNo] == 1 || abs(Walk) < 10) return;  //信号锁住，防止短时间多个信号
	Walk_Lock[FceNo] = 1;
	FormatString	s;
	ALARM(AL_INFO, 1002, s("收到钢坯步进完成信号, 炉号=%d 步进距离=%d", FceNo, Walk));
	try
	{
		const char* sql1, * sql2;
		_CommandPtr		cmd;
		_RecordsetPtr	rs1, rs2;

		if (Walk > 800 || Walk < -800)
		{
			ALARM(AL_WARNING, 1002, "炉号=%d 步进距离=%d 疑似有误，按670进行", FceNo, Walk);
			if (Walk > 800)  Walk = 670;
			if (Walk < -800)  Walk = -670;
			//return;
		}
		if (abs(Walk) < 10)  Walk = 0;

		int ZONE_CODE = 4000;
		int maxYPOS = 0;

		sql1 = s("select FCENO, FCEROW, SLAB_ID, YPOS from TRACK_MATERIAL where FceNo=%d and ZONE_CODE=%d and ROWNUM=1 order by YPOS desc", Walk, FceNo, 4000);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql1;
		rs1 = cmd->Execute(NULL, 0, adCmdText);
		int cnt = rs1->GetRecordCount();
		if (cnt >= 1)
		{
			if (!rs1->adoEOF && (int)rs1->GetCollect("YPOS") >= 46500) {
				ALARM(AL_INFO, 1004, true, s("加热炉%d号炉%d道钢坯 已达到炉长，暂停步进信号的位置调整", FceNo, (int)rs1->GetCollect("FCEROW")));
				rs1->Close();
				return;
			}
		}

		sql2 = s("update TRACK_MATERIAL set YPOS=YPOS+%d where FceNo=%d and ZONE_CODE=%d", Walk, FceNo, 4000);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql2;
		cmd->Execute(NULL, 0, adCmdText);



	}
	catch (_com_error& e)
	{
		ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));
	}

}


//出炉事件发送MES和TMK

void HTKMsgLooper::SlabDischarge(Database& dba, const int FceNo, char* SlabNo)
{
	//const char*	funcName = "SlabDischarge";
	FormatString		s;
	_CommandPtr		cmd, cmd_temp, cmdsub;
	_RecordsetPtr	rs_1, rs_2, rs_temp, rssub;
	char				sTemp[250];
	TimeStamp           _chargedTime;
	TimeStamp           _dischargedTime;
	TimeStamp			TNow;
	TimeStamp			FurnacetTime;
	ME004               ReplyMes;
	TB_SLAB_L2			ReplyPds;
	TNow.Now();

	const char* sql;
	const char* sqlsub;
	const char* sql_temp;
	int temp_heatsect_av = 0; //实际平均温度
	int temp_delta = 200; //温度边界判别
	int temp_up_a = 0;
	int temp_up_b = 0;
	int temp_dn_a = 0;
	int temp_dn_b = 0;

	int ZONE_CODE = 4000;

	int FCE_NO = 0;
	char SLAB_ID[30];
	char TRACK_ID[20];
	char PLAN_ID[20];
	char STEEL_GRADE[20];
	char CUSTOMER_STEEL_GRADE[20];
	char INTERNAL_STEEL_GRADECODE[20];

	int SLAB_LEN;
	int SLAB_WGT;
	int SLAB_THK;
	int SLAB_WID;
	int YPOS = FceLen - 800;
	short 		chargeTemp = 21;                  	//
	short 		dischargeTemp = 1205;               	//
	short 		slabtrgTemp = 1205;
	short 		reheatingMode = 2;               	//
	char 		chargedTime[24];             	//
	char 		dischargingTime[24];         	//
	short 		reheatingTime = 12;               	//
	long 		timePHZ = 12;                     	//
	long 		timeHZ1 = 123;                     	//
	long 		timeHZ2 = 1234;                     	//
	long 		timeHZ3 = 1243;                     	//
	long 		timeSZ = 234;                      	//
	short 		tempHZ1 = 0;
	short 		tempHZ2 = 0;
	short 		tempHZ3 = 0;
	short 		tempSZ = 0;
	short 		actLowCalValue = 4321;              	//
	short 		tempPHZTopEntry = 322;             	//
	short 		tempPHZTopExit = 890;              	//
	short 		tempHZ1TopSetup = 1234;             	//
	short 		tempHZ1TopEntry = 1224;             	//
	short 		tempHZ1TopExit = 1023;              	//
	short 		tempHZ2TopSetup = 1123;             	//
	short 		tempHZ2TopEntry = 1189;             	//
	short 		tempHZ2TopExit = 987;             	//
	short 		tempHZ3TopSetup = 123;             	//
	short 		tempHZ3TopEntry = 234;             	//
	short 		tempHZ3TopExit = 456;              	//
	short 		tempSZTopSetup = 452;              	//
	short 		tempSZTopEntry = 235;              	//
	short 		tempSZTopExit = 783;               	//
	short 		tempHZ1BottomSetup = 238;          	//
	short 		tempHZ1BottomEntry = 456;          	//
	short 		tempHZ1BottomExit = 972;           	//
	short 		tempHZ2BottomSetup = 325;          	//
	short 		tempHZ2BottomEntry = 457;          	//
	short 		tempHZ2BottomExit = 326;           	//
	short 		tempHZ3BottomSetup = 789;          	//
	short 		tempHZ3BottomEntry = 987;          	//
	short 		tempHZ3BottomExit = 387;           	//
	short 		tempSZBottomSetup = 863;           	//
	short 		tempSZBottomEntry = 297;           	//
	short 		tempSZBottomExit = 875;            	//
	float  		airSurCoHZ1Top = 1208.112;              	//
	float 		airSurCoHZ2Top = 2083.23;              	//
	float 		airSurCoHZ3Top = 2308.31;              	//
	float 		airSurCoSZTop = 3487.23;               	//
	float 		airSurCoHZ1Bottom = 3287.45;           	//
	float 		airSurCoHZ2Bottom = 1223.24;           	//
	float 		airSurCoHZ3Bottom = 2342.45;           	//
	float 		airSurCoSZBottom = 1253.23;            	//
	float 		rAirGasHZ1Top = 1211.34;               	//
	float 		rAirGasHZ2Top = 1355.2;               	//
	float 		rAirGasHZ3Top = 456.23;               	//
	float 		rAirGasSZTop = 3463.2;                	//
	float 		rAirGasHZ1Bottom = 3443.23;            	//
	float 		rAirGasHZ2Bottom = 2313.2;            	//
	float 		rAirGasHZ3Bottom = 3432.23;            	//
	float 		rAirGasSZBottom = 2356.9;             	//
	short 		topSurfaceTemp = 789;              	//
	short 		internalTemp = 1230;                	//
	short 		bottomSurfaceTemp = 1225;           	//

	int dischargeTemp_L2;
	Message msg;
	/* 获取加热炉均热部炉温的平均温度 */
	sql_temp = s("SELECT FCENO,HEATSECT,TF_UP_A,TF_UP_B,TF_DN_A,TF_DN_B FROM FCE_TEMP WHERE FCENO = %d and HEATSECT = 4", FceNo);
	cmd_temp = dba.CreateCommand();
	cmd_temp->CommandText = (_bstr_t)sql_temp;
	rs_temp = cmd_temp->Execute(NULL, 0, adCmdText);
	while (!rs_temp->adoEOF)
	{
		temp_up_a = (int)rs_temp->GetCollect("TF_UP_A");
		temp_up_b = (int)rs_temp->GetCollect("TF_UP_B");
		temp_dn_a = (int)rs_temp->GetCollect("TF_DN_A");
		temp_dn_b = (int)rs_temp->GetCollect("TF_DN_B");
		break;
	}
	temp_heatsect_av = (temp_up_a + temp_up_b + temp_dn_a + temp_dn_b) / 4; //均热段平均温度

	TEMP_DIST		Zone1Temp;
	memset(&Zone1Temp, 0x00, sizeof(Zone1Temp));
	for (int ii = 0; ii < NODE_MAX_X; ii++)
	{
		for (int jj = 0; jj < NODE_MAX_Y; jj++)
			Zone1Temp.T[ii][jj] = 0;
	}



	char SlabNotemp[4] = { "AAA" };
	if (strcmp(SlabNo, SlabNotemp) == 0)
	{
		//自动出钢
		sql = s("SELECT * FROM V_TRACK_MATERIAL WHERE ZONE_CODE = 4000 AND FCENO = %d and (FCEROW=%d or FCEROW=12) ORDER BY YPOS DESC", FceNo, 12);
	}
	else
	{
		//手动出钢
		sql = s("SELECT * FROM V_TRACK_MATERIAL WHERE ZONE_CODE = 4000 AND FCENO = %d and SLAB_ID= '%s'", FceNo, SlabNo);
		//sql = s("UPDATE TRACK_MATERIAL SET ZONE_CODE = 5000,DISCHARGE_TIME=sysdate WHERE SLAB_ID = '%s'", SlabNo);
	}

	//sql = s("SELECT * FROM V_TRACK_MATERIAL WHERE ZONE_CODE = 4000 AND FCENO = %d and (FCEROW=%d or FCEROW=12) ORDER BY YPOS DESC", FceNo, 12);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs_1 = cmd->Execute(NULL, 0, adCmdText);
	int cnt = 0;
	int ModStatus = 0;
	cnt = rs_1->GetRecordCount();
	while (!rs_1->adoEOF)
	{
		if ((int)rs_1->GetCollect("YPOS") + (int)rs_1->GetCollect("SLAB_WID") < ReadTagLong("minDisPos")) {
			ALARM(AL_INFO, 1004, true, s("加热炉%d号炉%d道钢坯 位置不够，请调整位置", FceNo, 12));

			const char* sqllog;
			_CommandPtr		cmdlog;
			sqllog = s("insert into TB_HMILOG(MESSAGE,METHODNAME,METHODDESC) values('加热炉%d号炉%d道钢坯 位置不够，请调整位置','%s','%s')",
				FceNo, 12, "HTKS", "处理出钢完成信号");
			cmdlog = dba.CreateCommand();
			cmdlog->CommandText = (_bstr_t)sqllog;
			cmdlog->Execute(NULL, 0, adCmdText);
			return;
		}


		int fileLen = 0;
		fileLen = rs_1->GetFields()->GetItem("Slab")->ActualSize;
		if (fileLen == sizeof(TEMP_DIST))
		{
			unsigned long* row_len;
			unsigned long objsize;
			_variant_t varBlob = rs_1->GetFields()->GetItem("Slab")->GetChunk(fileLen);
			char* pBuf = NULL;
			SafeArrayAccessData(varBlob.parray, (void**)&pBuf);
			memcpy(&Zone1Temp, pBuf, fileLen);
		}

		sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs_1->GetCollect("SLAB_ID")));
		sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs_1->GetCollect("PLAN_ID")));
		sprintf(TRACK_ID, "%s", (const char*)(_bstr_t)(rs_1->GetCollect("TRACK_ID")));


		sprintf(STEEL_GRADE, "%s", (const char*)(_bstr_t)(rs_1->GetCollect("STEELGRADE")));
		sprintf(CUSTOMER_STEEL_GRADE, "%s", (const char*)(_bstr_t)(rs_1->GetCollect("CUSTOMERSTEELGRADE")));
		sprintf(INTERNAL_STEEL_GRADECODE, "%s", (const char*)(_bstr_t)(rs_1->GetCollect("INTERNALSTEELGRADECODE")));


		SLAB_THK = (int)rs_1->GetCollect("SLAB_THK");
		SLAB_LEN = (int)rs_1->GetCollect("SLAB_LEN");
		SLAB_WGT = (int)rs_1->GetCollect("SLAB_WGT");
		SLAB_WID = (int)rs_1->GetCollect("SLAB_WID");
		YPOS = (int)rs_1->GetCollect("YPOS");
		ModStatus = (int)rs_1->GetCollect("STATUS");
		chargeTemp = (int)rs_1->GetCollect("CHARGETEMP");
		dischargeTemp = (int)rs_1->GetCollect("TEMP_AV");
		slabtrgTemp = (int)rs_1->GetCollect("SLABTRGTEMP");
		//FCE_NO= (int)rs_1->GetCollect("FCENO");


		/* 小于（实际平均温度 - 50C） 或 大于（实际平均温度 + 50C），给轧机实际平均温度*/
		if (dischargeTemp < temp_heatsect_av - temp_delta
			|| dischargeTemp > temp_heatsect_av + temp_delta)
		{
			dischargeTemp = temp_heatsect_av;
			ModStatus = 0;
		}
		dischargeTemp_L2 = dischargeTemp;
		_chargedTime = (TimeStamp)rs_1->GetCollect("CHARGE_TIME");
		_dischargedTime = (TimeStamp)rs_1->GetCollect("DISCHARGE_TIME");

		/*SYSTEMTIME sysTimeGet1;
		_variant_t varValue;
		varValue = rs_1->GetCollect("CHARGE_TIME");
		VariantTimeToSystemTime(varValue, &sysTimeGet1);

		SYSTEMTIME sysTimeGet2;
		_variant_t varValue2;
		varValue = rs_1->GetCollect("DISCHARGE_TIME");
		VariantTimeToSystemTime(varValue2, &sysTimeGet2);


		time_t tt1;
		time_t tt2;
		FILETIME ft1;
		FILETIME ft2;
		SystemTimeToFileTime(&sysTimeGet1, &ft1);
		ULARGE_INTEGER ui;
		ui.LowPart = ft1.dwLowDateTime;
		ui.HighPart = ft1.dwHighDateTime;
		tt1 = (DWORD)((LONGLONG)(ui.QuadPart - 116444736000000000) / 10000000);

		SystemTimeToFileTime(&sysTimeGet2, &ft2);
		ULARGE_INTEGER ui2;
		ui2.LowPart = ft2.dwLowDateTime;
		ui2.HighPart = ft2.dwHighDateTime;
		tt2 = (DWORD)((LONGLONG)(ui2.QuadPart - 116444736000000000) / 10000000);*/

		//SystemTimeToTime_t(sysTimeGet1, &tt1);
		//SystemTimeToTime_t(sysTimeGet2, &tt2);
		//FurnacetTime = _dischargedTime - _chargedTime;
		//INFCETIME
		reheatingTime = (int)rs_1->GetCollect("INFCETIME");

		timePHZ = 0;
		timeHZ1 = (int)rs_1->GetCollect("INTIME1");
		timeHZ2 = (int)rs_1->GetCollect("INTIME2");
		timeHZ3 = (int)rs_1->GetCollect("INTIME3");
		timeSZ = (int)rs_1->GetCollect("INTIME4");

		//actLowCalValue???
		//这些对应字段不一定对

		tempPHZTopEntry = 0;
		tempPHZTopExit = 0;

		tempHZ1TopSetup = 0;//Setup温度应该从工艺温度中取
		tempHZ1TopEntry = (int)rs_1->GetCollect("TC11");
		tempHZ1TopExit = (int)rs_1->GetCollect("TC12");

		tempHZ2TopSetup = 0;
		tempHZ2TopEntry = (int)rs_1->GetCollect("TC21");
		tempHZ2TopExit = (int)rs_1->GetCollect("TC22");
		tempHZ3TopSetup = 0;
		tempHZ3TopEntry = (int)rs_1->GetCollect("TC31");
		tempHZ3TopExit = (int)rs_1->GetCollect("TC32");
		tempSZTopSetup = 0;
		tempSZTopEntry = (int)rs_1->GetCollect("TC41");
		tempSZTopExit = (int)rs_1->GetCollect("TC42");
		tempHZ1 = (tempHZ1TopEntry + tempHZ1TopExit) / 2;
		tempHZ2 = (tempHZ2TopEntry + tempHZ2TopExit) / 2;
		tempHZ3 = (tempHZ3TopEntry + tempHZ3TopExit) / 2;
		tempSZ = (tempSZTopEntry + tempSZTopExit) / 2;

		tempHZ1BottomSetup = 0;
		tempHZ1BottomEntry = (int)rs_1->GetCollect("TC11");
		tempHZ1BottomExit = (int)rs_1->GetCollect("TC12");
		tempHZ2BottomSetup = 0;
		tempHZ2BottomEntry = (int)rs_1->GetCollect("TC21");
		tempHZ2BottomExit = (int)rs_1->GetCollect("TC22");
		tempHZ3BottomSetup = 0;
		tempHZ3BottomEntry = (int)rs_1->GetCollect("TC31");
		tempHZ3BottomExit = (int)rs_1->GetCollect("TC32");
		tempSZBottomSetup = 0;
		tempSZBottomEntry = (int)rs_1->GetCollect("TC41");
		tempSZBottomExit = (int)rs_1->GetCollect("TC42");


		topSurfaceTemp = 0;
		internalTemp = 0;
		bottomSurfaceTemp = 0;
		break;
	}


	if (cnt <= 0)
	{
		ALARM(AL_INFO, 1004, true, s("加热炉%d号炉%d道未找到钢坯", FceNo, 12));

		const char* sqllog;
		_CommandPtr		cmdlog;
		sqllog = s("insert into TB_HMILOG(MESSAGE,METHODNAME,METHODDESC) values('加热炉%d号炉%d道未找到钢坯','%s','%s')",
			FceNo, 12, "HTKS", "处理出钢完成信号");
		cmdlog = dba.CreateCommand();
		cmdlog->CommandText = (_bstr_t)sqllog;
		cmdlog->Execute(NULL, 0, adCmdText);

		return;
	}


	//电文总长度 1
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", sizeof(ReplyMes));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes), NULL, 4, sTemp);
	sprintf(ReplyMes.Msg_Length, "%s", sTemp);

	//电文号 2
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "JRME004");
	CSPLITSTR::PadRightBlank(7, sTemp);
	sprintf(ReplyMes.Message_ID, "%s", sTemp);
	//发送日期
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", s("%04d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
	CSPLITSTR::PadRightBlank(8, sTemp);
	sprintf(ReplyMes.Message_Date, "%s", sTemp);
	//发送时间
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes.Time, "%s", sTemp);
	//发送方
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "JR");
	CSPLITSTR::PadRightBlank(2, sTemp);
	sprintf(ReplyMes.Sender, "%s", sTemp);
	//接收方
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "ME");
	CSPLITSTR::PadRightBlank(2, sTemp);
	sprintf(ReplyMes.Receiver, "%s", sTemp);
	//电文类型
	//memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", "C");
	//CSPLITSTR::PadRightBlank(1, sTemp);
	//sprintf(ReplyMes.Ret_Code, "%s", sTemp);
	ReplyMes.Ret_Code = 'C';

	//计划号
	memset(sTemp, 0x00, sizeof(sTemp));
	strncpy(sTemp, TRACK_ID, 20);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.L3_production_plan_No, "%s", sTemp);

	//钢卷号 
	memset(sTemp, 0x00, sizeof(sTemp));
	strncpy(sTemp, TRACK_ID, 20);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.Coil_No, "%s", sTemp);

	//板坯号
	memset(sTemp, 0x00, sizeof(sTemp));
	strncpy(sTemp, SLAB_ID, 20);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.Slab_No, "%s", sTemp);
	//钢种牌号
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", STEEL_GRADE);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.Steel_grade_code, "%s", sTemp);
	//客户需求钢种牌号（喷印）
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", CUSTOMER_STEEL_GRADE);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.Customer_Steel_gradecode, "%s", sTemp);
	//内部钢种牌号
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", INTERNAL_STEEL_GRADECODE);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.Internal_Steel_grade_code, "%s", sTemp);

	//出炉炉号
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", FCE_NO);
	CSPLITSTR::AddLeftZeroStr(FCE_NO, NULL, 2, sTemp);
	sprintf(ReplyMes.OUT_furnace_number, "%s", sTemp);
	//出炉班组
	memset(sTemp, 0x00, sizeof(sTemp));
	ReadTagString("SHIFT_GROUP", sTemp, sizeof(sTemp));
	CSPLITSTR::PadRightBlank(1, sTemp);
	//sprintf(ReplyMes.IN_FURNACE_SHIFT_NO, "%c", sTemp);
	ReplyMes.OUT_FURNACE_SHIFT_NO = sTemp[0];

	//加热炉目标出炉温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", slabtrgTemp);
	CSPLITSTR::AddLeftZeroStr(slabtrgTemp, NULL, 10, sTemp);
	sprintf(ReplyMes.Furnace_aim_temperature, "%s", sTemp);

	//出炉时刻
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes.OUT_FURNACE_TIME, "%s", sTemp);
	//出炉温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", dischargeTemp);
	CSPLITSTR::AddLeftZeroStr(dischargeTemp, NULL, 10, sTemp);
	sprintf(ReplyMes.OUT_FURNACE_TEMP, "%s", sTemp);
	//预加热段温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", tempHZ1);
	CSPLITSTR::AddLeftZeroStr(tempHZ1, NULL, 10, sTemp);
	sprintf(ReplyMes.PREHEATING_REAL, "%s", sTemp);
	//加热一段温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", tempHZ2);
	CSPLITSTR::AddLeftZeroStr(tempHZ2, NULL, 10, sTemp);
	sprintf(ReplyMes.PREHEATING1_REAL, "%s", sTemp);
	//加热二段温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", tempHZ3);
	CSPLITSTR::AddLeftZeroStr(tempHZ3, NULL, 10, sTemp);
	sprintf(ReplyMes.PREHEATING2_REAL, "%s", sTemp);
	//均热段温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", tempSZ);
	CSPLITSTR::AddLeftZeroStr(tempSZ, NULL, 10, sTemp);
	sprintf(ReplyMes.SOAKING_ZONE_REAL, "%s", sTemp);
	//预加热段在炉时间
	memset(sTemp, 0x00, sizeof(sTemp));
	timeHZ1 = min(timeHZ1, 999);
	timeHZ1 = max(timeHZ1, 0);
	//sprintf(sTemp, "%03d", timeHZ1);
	CSPLITSTR::AddLeftZeroStr(timeHZ1, NULL, 3, sTemp);
	sprintf(ReplyMes.PREHEATING_time, "%s", sTemp);
	//加热一段在炉时间
	memset(sTemp, 0x00, sizeof(sTemp));
	timeHZ2 = min(timeHZ2, 999);
	timeHZ2 = max(timeHZ2, 0);
	//sprintf(sTemp, "%03d", timeHZ2);
	CSPLITSTR::AddLeftZeroStr(timeHZ2, NULL, 3, sTemp);
	sprintf(ReplyMes.PREHEATING1_time, "%s", sTemp);
	//加热二段在炉时间
	memset(sTemp, 0x00, sizeof(sTemp));
	timeHZ3 = min(timeHZ3, 999);
	timeHZ3 = max(timeHZ3, 0);
	//sprintf(sTemp, "%03d", timeHZ3);
	CSPLITSTR::AddLeftZeroStr(timeHZ3, NULL, 3, sTemp);
	sprintf(ReplyMes.PREHEATING2_time, "%s", sTemp);
	//均热段在炉时间
	memset(sTemp, 0x00, sizeof(sTemp));
	timeSZ = min(timeSZ, 999);
	timeSZ = max(timeSZ, 0);
	//sprintf(sTemp, "%03d", timeSZ);
	CSPLITSTR::AddLeftZeroStr(timeSZ, NULL, 3, sTemp);
	sprintf(ReplyMes.SOAKING_ZONE_time, "%s", sTemp);


	//固溶温度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", slabtrgTemp - 5);
	////CSPLITSTR::AddLeftZeroStr(slabtrgTemp - 5, NULL, 10, sTemp);
	////sprintf(ReplyMes.Solid_solution_temp, "%s", sTemp);
	//固溶时间
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", 20);
	////CSPLITSTR::AddLeftZeroStr(20, NULL, 10, sTemp);
	////sprintf(ReplyMes.Solid_solution_time, "%s", sTemp);

	//总在炉时间
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", FurnacetTime.ToShortString(false));  //
	//sprintf(sTemp, "%d", tt2-tt1);
	CSPLITSTR::AddLeftZeroStr(reheatingTime, NULL, 10, sTemp);
	sprintf(ReplyMes.Furnace_time_real, "%s", sTemp);
	//板坯厚度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", SLAB_THK);
	CSPLITSTR::AddLeftZeroStr(SLAB_THK, NULL, 10, sTemp);
	sprintf(ReplyMes.OUT_PLY, "%s", sTemp);

	//板坯宽度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", SLAB_WID);
	CSPLITSTR::AddLeftZeroStr(SLAB_WID, NULL, 10, sTemp);
	sprintf(ReplyMes.OUT_WIDTH, "%s", sTemp);
	//板坯长度
	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%d", SLAB_LEN);
	CSPLITSTR::AddLeftZeroStr(SLAB_LEN, NULL, 10, sTemp);
	sprintf(ReplyMes.OUT_LEN, "%s", sTemp);


	//出炉牌号 33       
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", STEEL_GRADE);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes.OUT_SIGN, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(200, sTemp);
	sprintf(ReplyMes.REMARK, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(10, sTemp);
	sprintf(ReplyMes.REMARK1, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(10, sTemp);
	sprintf(ReplyMes.REMARK2, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(10, sTemp);
	sprintf(ReplyMes.REMARK3, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(10, sTemp);
	sprintf(ReplyMes.REMARK4, "%s", sTemp);

	//结束符 39
	ReplyMes.Ending_Flag = 0x0a;



	sql = s("UPDATE TRACK_MATERIAL SET ZONE_CODE = 5000,DISCHARGE_TIME=sysdate WHERE SLAB_ID = '%s'", SLAB_ID);
	//sql = s("DELETE FROM TRACK_MATERIAL WHERE SLAB_ID = '%s'AND FCENO = %d", slabId, FceNo);	
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, true, "%s出炉更新数据成功", SLAB_ID);

	sql = s("update SB_L3_PDI set RET_CODE='F' where trim(SLAB_NO) = '%s'", SLAB_ID);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);

	sql = s("insert into TB_PRODUCT select FCENO,TRACK_ID,PLAN_ID,SLAB_ID,FCEROW,STEELGRADE,SLAB_THK,SLAB_WID,SLAB_LEN,COIL_THK,COIL_WID,COIL_LEN,SLAB_WGT,COIL_WGT,CHARGE_TIME,sysdate,INTIME1,INTIME2,INTIME3,INTIME4,TEMP_UP,TEMP_DN,TEMP_CT,TEMP_AV,TEMP_DT,CHARGETEMP,SLABTRGTEMP,R2,DISCYCLE,GAS,ENERGE,HISCURVE,HEATCURVE,R2_TARGET,HEADTEMP,MIDTEMP,TAILTEMP,AVGTEMP,STDVTEMP,R2TCurve,MAXTEMP,TEMP_CURVE,TC11,TC21,TC31,TC41,TC42,INSOAKTIME from V_Track_Material where SLAB_ID = '%s'", SLAB_ID);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, true, "%s出炉记录插入成功", SLAB_ID);

	if (ReadTagLong("IsSendToMes") == 1)
	{
		ALARM(AL_INFO, 1002, true, s("准备完数据出炉电文，准备发送到MES"));
		msg.SetId(EVENT_DATA_DISCHARGE);
		msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
		//msg.AddParam("SlabNo", ReplyMes.Slab_No);
		char			TelDataBuff[1024];
		memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
		strncpy(TelDataBuff, ReplyMes.Msg_Length, sizeof(ReplyMes));
		ALARM(AL_INFO, 1002, true, s("出炉电文=%s", TelDataBuff));
		msg.Send("MDS");
	}
	else
	{
		char			TelDataBuff[1024];
		memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
		strncpy(TelDataBuff, ReplyMes.Msg_Length, sizeof(ReplyMes));
		ALARM(AL_INFO, 1002, true, s("出炉电文=%s", TelDataBuff));
	}

	/***********************************************************************发送出炉完成电文给轧线L2******************************************************************************************************************/

	Message msg2;
	FH007 ReplyMes2;

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "FH007");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes2.Message_ID, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.DateTime, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes2), NULL, 4, sTemp);
	sprintf(ReplyMes2.Msg_Length, "%s", sTemp);



	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", TNow.ToShortString(false));
	CSPLITSTR::PadRightBlank(14, sTemp);
	sprintf(ReplyMes2.ReseTime, "%s", sTemp);

	sprintf(ReplyMes2.Slab_No, "%s", ReplyMes.Slab_No);
	sprintf(ReplyMes2.Coil_No, "%s", ReplyMes.Coil_No);



	sprintf(ReplyMes2.FceNo, "0%d", FceNo);
	sprintf(ReplyMes2.FceRow, "%s", "01");

	sprintf(ReplyMes2.DischargeTime, "%s", TNow.ToShortString(false));

	//出炉温度
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%d", dischargeTemp_L2);
	CSPLITSTR::AddLeftZeroStr(dischargeTemp_L2, NULL, 4, sTemp);
	sprintf(ReplyMes2.DischargeTemp, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%d", SLAB_THK);
	CSPLITSTR::AddLeftZeroStr(SLAB_THK, NULL, 5, sTemp);
	sprintf(ReplyMes2.Slab_Thickness, "%s", sTemp);

	//查找下一出炉板坯
	char        Next_Coil_No[20];
	int        Next_FceNo = 0;                  //炉号
	int        Next_FceRow = 0;                  //列号
	sql = s("SELECT *  FROM V_DISCHARGELIST_MILPREF_SEQ WHERE SLAB_ID<>'%s'", SLAB_ID);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	_RecordsetPtr rs = cmd->Execute(NULL, 0, adCmdText);
	sprintf(Next_Coil_No, "%s", "");
	while (!rs->adoEOF)
	{
		Next_FceNo = (int)rs->GetCollect("FCENO");
		Next_FceRow = 1;
		strcpy(Next_Coil_No, (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
		break;
	}

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", Next_Coil_No);
	CSPLITSTR::PadRightBlank(20, sTemp);
	sprintf(ReplyMes2.Next_Coil_No, "%s", sTemp);

	sprintf(ReplyMes2.Next_FceNo, "0%d", Next_FceNo);
	sprintf(ReplyMes2.Next_FceRow, "%s", "01");


	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "");
	CSPLITSTR::PadRightBlank(42, sTemp);
	sprintf(ReplyMes2.Reserved, "%s", sTemp);

	ReplyMes2.Ending_Flag = 0x0a;

	char			TelDataBuff[1024];
	memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
	strncpy(TelDataBuff, ReplyMes2.Message_ID, sizeof(ReplyMes2));
	ALARM(AL_INFO, 1002, true, s("记录发送TMK出炉电文日志=%s", TelDataBuff));
	if (ReadTagLong("IsSendTMK") == 1)
	{
		msg2.SetId(EVENT_DISCHARGE_COMPLETE);
		msg2.AddParam("TelData", &ReplyMes2, sizeof(ReplyMes2));
		msg2.Send("PDS");
	}
	else
	{
		char			TelDataBuff[1024];
		memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
		strncpy(TelDataBuff, ReplyMes2.Message_ID, sizeof(ReplyMes2));
		ALARM(AL_INFO, 1002, true, s("发送TMK出炉电文=%s", TelDataBuff));
	}

	WriteTagString(s("DisChargeTime%d", FceNo), TNow.ToString(false));

	NextDisSlab_Tel(dba);
}

void HTKMsgLooper::CopySlabTemp(TEMP_DIST Tin, TEMP_DIST& Tout, double* vTemp)
{
	int i, j;
	Tout.pts_x = Tin.pts_x;
	Tout.pts_y = Tin.pts_y;
	Tout.T_avg = Tin.T_avg;
	Tout.T_ct = Tin.T_ct;
	Tout.T_dt = Tin.T_dt;
	Tout.T_sur = Tin.T_sur;

	for (j = 0; j <= Tin.pts_y; j++)
	{
		Tout.Mesh_dY[j] = Tin.Mesh_dY[j];
		Tout.Mesh_Y[j] = Tin.Mesh_Y[j];
	}
	for (i = 0; i <= Tin.pts_x; i++)
	{
		Tout.Mesh_dX[i] = Tin.Mesh_dX[i];
		Tout.Mesh_X[i] = Tin.Mesh_X[i];
		for (j = 0; j <= Tin.pts_y; j++)
		{
			Tout.T[i][j] = Tin.T[i][j];
		}
	}
	double T_av = 0;
	for (j = 2; j <= Tin.pts_y + 1; j++)
	{
		T_av = 0;
		for (i = 2; i <= Tin.pts_x + 1; i++)
		{
			T_av = T_av + Tin.T[i][j] * (Tin.Mesh_X[i - 1] - Tin.Mesh_X[i - 2]);
		}
		vTemp[j] = T_av / (Tin.Mesh_X[Tin.pts_x] - Tin.Mesh_X[0]);
	}

	vTemp[1] = vTemp[2];
	vTemp[0] = vTemp[1];
	vTemp[Tin.pts_y + 2] = vTemp[Tin.pts_y + 1];
	/*T_av = 0;
	for (j = 2; j <= Tin.pts_y+1; j++)
	{
		T_av = T_av + vTemp[j];
	}
	vTemp[Tin.pts_y + 2] = T_av / Tin.pts_y;*/
}

// 出炉完成，根据原系统数据库表第一卷板坯号和入炉时间判断是否出炉完成。
//void HTKMsgLooper::SlabDischarge(Database &dba, int FceNo, int FCERow)
//{
//	
//	FormatString	s;
//	ALARM(AL_INFO, 1002, s("执行钢坯出炉完成信号, 炉号=%d 列号=%d", FceNo, FCERow));
//	WriteTagLong(s("Delay_Time%d", FceNo),0);
//
//	
//	char	DisCharge_LastTime[32];	
//	ReadTagString(s("DisChargeTime%d", FceNo), DisCharge_LastTime, sizeof(DisCharge_LastTime));
//	TimeStamp  LastDisChargeTime(DisCharge_LastTime);
//	char				sTemp[64];
//	TimeStamp ChargedTime;
//
//	float dT_Dis;
//	TimeStamp t;
//	__int64 T_DisChargeTime;
//	char	DisCharge_ThisTime[32];
//	T_DisChargeTime=t.Now();
//	dT_Dis = t - LastDisChargeTime;
//	dT_Dis = max(dT_Dis, 0);
//	dT_Dis = min(dT_Dis, 1800);
//	sprintf(DisCharge_ThisTime, "%s", TimeStamp(T_DisChargeTime).ToString(false));
//	WriteTagString(s("DisChargeTime%d", FceNo), DisCharge_ThisTime);
//	WriteTagString("DisChargeTime", DisCharge_ThisTime);
//	
//
//	const char*		sql;
//	const char*		sql0;
//	const char*		sql1;
//	const char*		sql2;
//	const char*		sql3;
//	const char*		sql4;
//	_CommandPtr		cmd;
//	_RecordsetPtr	rs;
//	int ZONE_CODE;
//	int ZONE_CODE_0;
//	int Row = 0;
//	
//
//	int DisDtao = 0;
//			
//	ZONE_CODE = 4000 ;	
//
//	char _Row[10];
//	
//	sprintf(_Row, "%s%d%s", "%%", FCERow, "%%");
//	char SLAB_ID[12];
//	sprintf(SLAB_ID, " ");
//	ReadTagString(s("FCE%d_DISCHARGE.SSPARE1",FceNo), SLAB_ID, sizeof(SLAB_ID));
//	if (strlen(SLAB_ID) < 8)
//	{
//		ALARM(AL_INFO, 1002, s("钢坯号有效长度误,失败"));
//		return;
//		
//	}
//	else
//	{
//		ALARM(AL_INFO, 1002, s("执行钢坯出炉,钢坯号=%s", SLAB_ID));
//		sql = s("select * from  V_TRACK_MATERIAL where SLAB_ID='%s' order by YPOS desc", SLAB_ID);
//	}
//	
//	
//	cmd = dba.CreateCommand();
//	cmd->CommandText = (_bstr_t)sql;
//	rs = cmd->Execute(NULL, 0, adCmdText);
//	int cnt = 0, i = 0;
//	cnt = rs->GetRecordCount();
//	if (cnt < 1)
//	{
//		ALARM(AL_INFO, 1002, sql);
//		ALARM(AL_WARNING, 1002, s("对应列未找到出炉钢坯，找其它列最前面钢坯"));
//		return;
//	}
//	
//	char TRACK_ID[30];
//	char PLAN_ID[30];
//	int SLAB_LEN;
//	int SLAB_WGT;
//	int YPOS= FceLen-800;
//	float K = 1.0;
//	Message msg;
//	Tel_PHF201			ReplyMes;
//
//	memset(&ReplyMes, 0x00, sizeof(ReplyMes));
//	strcpy(SLAB_ID, "#");
//	while (!rs->adoEOF)
//	{
//		strcpy(SLAB_ID, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));		
//		strcpy(PLAN_ID, (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
//		SlabDischarge(dba, FceNo, FCERow);
//		break;
//	}
//		
//	DisDtao = dT_Dis;		
//
//	dba.BeginTrans("dba.udl");
//	sql = s("update TRACK_MATERIAL set ZONE_CODE=5000,DISCHARGE_TIME=sysdate,DISCYCLE=%d where SLAB_ID='%s'", DisDtao,SLAB_ID);
//	cmd = dba.CreateCommand();
//	cmd->CommandText = (_bstr_t)sql;
//	cmd->Execute(NULL, 0, adCmdText);
//	dba.CommitTrans("dba.udl");
//
//	
//	ALARM(AL_INFO, 1002, s("钢坯号=%s出钢操作完成", SLAB_ID));
//		
//	
//		
//
//	ALARM(AL_INFO, 1002, true, s("往出炉电文记录信息=%S，准备发送到MES", SLAB_ID));
//	msg.SetId(EVENT_DISCHARGE_COMPLETE);
//	msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
//	msg.AddParam("SlabNo", SLAB_ID);
//	msg.Send("MDS");
//			   	
//	//设置步进梁动作
//	//SetBeamWalk(dba, FceNo,0);
//}
void HTKMsgLooper::SetDisChargeOrder(int FceNo)
{
	FormatString	s;
	Message msg;
	Tel_PHF203			ReplyMes;


	short   msgId = 0;
	short	telLength = 0;
	short	furNo = 0;
	short	rowNo = 0;
	short	width1 = 0;
	short	gap = 0;
	short	flag = 0;
	short	width2 = 0;
	TimeStamp			TNow;
	char				sTemp[64];
	memset(&ReplyMes, 0x00, sizeof(ReplyMes));
	TNow.Now();

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes), NULL, 4, sTemp);
	sprintf(ReplyMes.Len, "%s", sTemp);
	ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMes.Len));
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "PHF203");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes.TelID, "%s", sTemp);
	sprintf(ReplyMes.SendDate, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
	sprintf(ReplyMes.SendTime, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
	sprintf(ReplyMes.Sender, "%s", "PH");
	sprintf(ReplyMes.Receiver, "%s", "F2");
	sprintf(ReplyMes.FunctionCode, "%s", "D");

	ReplyMes.msgId = msgId;
	ReplyMes.telLength = sizeof(ReplyMes);

	ReplyMes.furNo = furNo;
	ReplyMes.rowNo = rowNo;
	ReplyMes.width1 = width1;
	ReplyMes.gap = gap;
	ReplyMes.flag = flag;
	ReplyMes.width2 = width2;
	ReplyMes.Ext = 0x0a;

	ALARM(AL_INFO, 1002, true, s("准备完出炉设定电文=%d，准备发送到BXL2", FceNo));
	msg.SetId(EVENT_FORCE_DISCHARGE);
	msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
	msg.Send("MDS");
}
//出钢设定
void HTKMsgLooper::SetDisChargeOrder(Database& dba, char* SlabNo)
{
	FormatString	s;
	//Message			Msg;
	//Tel_4207_PDI	ReplyMes;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	int		cnt = 0;
	short	furNo = 0;
	short	rowNo = 0;
	int		SLAB_WID = 0;
	int		SLAB_LEN = 0;
	TimeStamp			TNow;
	char				sTemp[64];

	sql = s("SELECT SLAB_ID,PLAN_ID,FCEROW,SLABTRGTEMP,FCENO,SLAB_LEN,SLAB_WID FROM TRACK_MATERIAL WHERE SLAB_ID='%s' AND ZONE_CODE=4000 ORDER BY YPOS DESC,FCEROW ASC", SlabNo);
	ALARM(AL_INFO, 1004, true, sql);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	cnt = rs->GetRecordCount();
	if (cnt <= 0)
	{
		//sprintf(ReplyMes.slabId, "%s", "");
		//sprintf(ReplyMes.plateId, "");
		//ReplyMes.dischargeTime = 999;
		furNo = 0;
		rowNo = 0;
		SLAB_WID = 0;
		SLAB_LEN = 0;
	}
	else
	{
		while (!rs->adoEOF)
		{
			//strcpy(ReplyMes.slabId, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
			//strcpy(ReplyMes.plateId, (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
			//ReplyMes.dischargeTime = (int)rs->GetCollect("SLABTRGTEMP");
			furNo = (int)rs->GetCollect("FCENO");
			rowNo = (int)rs->GetCollect("FCEROW");
			SLAB_WID = (int)rs->GetCollect("SLAB_WID");
			SLAB_LEN = (int)rs->GetCollect("SLAB_LEN");
			break;
		}
		//ALARM(AL_INFO, 1004, true, s("向PT发送4207电文-即将出炉钢坯%s信息", ReplyMes.slabId));
		//Msg.SetId(EVENT_MILL_PACING);
		//Msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
		//Msg.Send("PDS");

		int LongSlab = ReadTagLong("LongSlab");


		Message msg;
		Tel_PHF203			ReplyMds;

		short   msgId = 0;
		short	telLength = 0;
		short	width1 = 0;
		short	gap = 0;
		short	flag = 0;
		short	width2 = 0;
		memset(&ReplyMds, 0x00, sizeof(ReplyMds));
		TNow.Now();

		memset(sTemp, 0x00, sizeof(sTemp));
		CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMds), NULL, 4, sTemp);
		sprintf(ReplyMds.Len, "%s", sTemp);
		ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMds.Len));
		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "PHF203");
		CSPLITSTR::PadRightBlank(6, sTemp);
		sprintf(ReplyMds.TelID, "%s", sTemp);
		sprintf(ReplyMds.SendDate, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
		sprintf(ReplyMds.SendTime, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
		sprintf(ReplyMds.Sender, "%s", "PH");
		sprintf(ReplyMds.Receiver, "%s", "F2");
		sprintf(ReplyMds.FunctionCode, "%s", "D");

		ReplyMds.msgId = msgId;
		ReplyMds.telLength = sizeof(ReplyMds);
		ReplyMds.furNo = furNo;
		ReplyMds.rowNo = rowNo;
		if (rowNo == 1)
		{
			ReplyMds.width1 = SLAB_WID;
			ReplyMds.width2 = 0;
		}
		else if (rowNo == 2)
		{
			ReplyMds.width1 = 0;
			ReplyMds.width2 = SLAB_WID;
		}
		else
		{
			ReplyMds.width1 = 0;
			ReplyMds.width2 = 0;
		}
		if (SLAB_LEN >= LongSlab) flag = 1;
		else flag = 0;
		ReplyMds.flag = flag;
		ReplyMds.gap = 50;
		ReplyMds.Ext = 0x0a;

		ALARM(AL_INFO, 1002, true, s("准备完出炉设定电文%d炉%d道次，准备发送到BXL2", furNo, rowNo));
		msg.SetId(EVENT_FORCE_DISCHARGE);
		msg.AddParam("TelData", &ReplyMds, sizeof(ReplyMds));
		msg.Send("MDS");
	}
}


//装钢设定
void HTKMsgLooper::SetChargeOrder(int FceNo)
{

	FormatString	s;
	FormatString	slabId;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	Database	dba("dba.udl");
	Message msg;
	short   msgId = 0;
	short	telLength = 0;
	short	furNo = 0;
	short	rowNo = 0;
	short	width1 = 0;
	short	gap = 0;
	short	flag = 0;
	short	width2 = 0;
	TimeStamp			TNow;
	char				sTemp[64];
	Tel_PHF202			ReplyMes;

	//if (!select_TRACK_MATERIAL_exisit(FceNo)==NULL) {
	//	sql = s("update TRACK_MATERIAL set ZONE_CODE = %d WHERE SLAB_ID = '%s'",4000, slabId);
	//	ALARM(AL_INFO, 1004, true, sql);

	//		cmd = dba.CreateCommand();
	//		cmd->CommandText = (_bstr_t)sql;
	//		cmd->Execute(NULL, 0, adCmdText);

	//}
	//else {
	//
	//}

	memset(&ReplyMes, 0x00, sizeof(ReplyMes));
	TNow.Now();

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes), NULL, 4, sTemp);
	sprintf(ReplyMes.Len, "%s", sTemp);
	ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMes.Len));
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "PHF202");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes.TelID, "%s", sTemp);
	sprintf(ReplyMes.SendDate, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
	sprintf(ReplyMes.SendTime, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
	sprintf(ReplyMes.Sender, "%s", "PH");
	sprintf(ReplyMes.Receiver, "%s", "F2");
	sprintf(ReplyMes.FunctionCode, "%s", "D");

	ReplyMes.msgId = msgId;
	ReplyMes.telLength = sizeof(ReplyMes);

	ReplyMes.furNo = furNo;
	ReplyMes.rowNo = rowNo;
	ReplyMes.width1 = width1;
	ReplyMes.gap = gap;
	ReplyMes.flag = flag;
	ReplyMes.width2 = width2;
	ReplyMes.Ext = 10;

	ALARM(AL_INFO, 1002, true, s("准备完装炉设定电文=%d，准备发送到BXL2", FceNo));
	msg.SetId(EVENT_FORCE_CHARGE);
	msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
	msg.Send("MDS");
}


void  HTKMsgLooper::SlabReject(Database& dba, char* SlabNo)
{
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	char	SLAB_ID[18];
	char	PLAN_ID[18];
	Message msg;
	Tel_PHF205			ReplyMes;
	TimeStamp			TNow;
	char				sTemp[64];
	char    rejectType;
	short	length = 2510;
	short	thickness = 230;
	short	width = 2080;
	char	rejectTime[14];
	char	rejectReason[2];
	float	weight = 5.12;

	TNow.Now();
	sql = s("select PLAN_ID,SLAB_ID from  TRACK_MATERIAL where SLAB_ID='%s'", SlabNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, sql);
	while (!rs->adoEOF)
	{
		sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));

		sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		break;
	}
	memset(&ReplyMes, 0x00, sizeof(ReplyMes));

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMes), NULL, 4, sTemp);
	sprintf(ReplyMes.Len, "%s", sTemp);
	ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMes.Len));
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "PHF205");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMes.TelID, "%s", sTemp);
	sprintf(ReplyMes.SendDate, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
	sprintf(ReplyMes.SendTime, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
	sprintf(ReplyMes.Sender, "%s", "PH");
	sprintf(ReplyMes.Receiver, "%s", "F2");
	sprintf(ReplyMes.FunctionCode, "%s", "D");

	ReplyMes.rejectType = '1';

	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", SlabNo);
	//20240628-lyh
	sprintf(sTemp, "%s", PLAN_ID);
	CSPLITSTR::PadRightBlank(16, sTemp);
	sprintf(ReplyMes.slabNo, "%s", sTemp);

	ReplyMes.length = length;
	ReplyMes.thickness = thickness;
	ReplyMes.width = width;

	sprintf(ReplyMes.rejectTime, "%s", TNow.ToShortString(false));

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "R");
	CSPLITSTR::PadRightBlank(2, sTemp);
	sprintf(ReplyMes.rejectReason, "%s", sTemp);

	ReplyMes.weight = weight;

	ReplyMes.Ext = 10;
	ALARM(AL_INFO, 1002, true, s("准备完钢坯吊销电文=%s，准备发送到BXL2", SlabNo));
	msg.SetId(EVENT_SLAB_REJECT);
	msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
	msg.AddParam("SlabNo", SlabNo);
	msg.Send("MDS");

	sql = s("UPDATE TRACK_MATERIAL SET ZONE_CODE = 5000,DISCHARGE_TIME=sysdate WHERE SLAB_ID = '%s'", SLAB_ID);
	//sql = s("DELETE FROM TRACK_MATERIAL WHERE SLAB_ID = '%s'AND FCENO = %d", slabId, FceNo);	
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);
	WriteTagLong("EVENT_SLABREJECT_TEST", 0);
}

void  HTKMsgLooper::SlabRejectHMI(Database& dba, char* SlabNo)
{
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	char	SLAB_ID[30];
	char	PLAN_ID[30];
	Message msg;
	Message msg2;
	//FH000			ReplyMes2;
	TimeStamp			TNow;
	char				sTemp[64];
	char    rejectType;
	short	length = 2510;
	short	thickness = 230;
	short	width = 2080;
	char	rejectTime[14];
	char	rejectReason[2];
	float	weight = 5.12;

	TNow.Now();
	sql = s("select PLAN_ID,SLAB_ID from  TRACK_MATERIAL where SLAB_ID='%s'", SlabNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, sql);
	while (!rs->adoEOF)
	{
		sprintf(PLAN_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));

		sprintf(SLAB_ID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		break;
	}
	int cnt_j = rs->GetRecordCount();
	if (cnt_j > 0)
	{
		//sql = s("UPDATE TRACK_MATERIAL SET ZONE_CODE = 5000,DISCHARGE_TIME=sysdate WHERE SLAB_ID = '%s'", SLAB_ID);
		sql = s("DELETE FROM TRACK_MATERIAL WHERE SLAB_ID = '%s'", SLAB_ID);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);

		ALARM(AL_INFO, 1002, true, s("板坯号%s已吊销", SLAB_ID));
	}
	else
	{
		ALARM(AL_INFO, 1002, true, s("板坯号%s吊销失败，失败原因不存在", SLAB_ID));
	}
	/*if (ReadTagLong("IsSendTMK") == 1)
	{
		msg2.SetId(EVENT_SLAB_REJECT);
		msg2.AddParam("TelData", &ReplyMes2, sizeof(ReplyMes2));
		msg2.Send("PDS");
	}
	else
	{
		char			TelDataBuff[1024];
		memset(TelDataBuff, 0x00, sizeof(TelDataBuff));
		strncpy(TelDataBuff, ReplyMes2.Message_ID, sizeof(ReplyMes2));
		ALARM(AL_INFO, 1002, true, s("发送TMK出炉电文=%s", TelDataBuff));
	}
	*/
}
void  HTKMsgLooper::SaveToTBPRODUCT(Database& dba)
{
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;



	//sql = s("insert into TB_PRODUCT select FCENO,TRACK_ID,PLAN_ID,SLAB_ID,FCEROW,STEELGRADE,SLAB_THK,SLAB_WID,SLAB_LEN,COIL_THK,COIL_WID,COIL_LEN,SLAB_WGT,COIL_WGT,CHARGE_TIME,DISCHARGE_TIME,INTIME0,INTIME1,INTIME2,INTIME3,INTIME4,TEMP_UP,TEMP_DN,TEMP_CT,TEMP_AV,TEMP_DT,CHARGETEMP,SLABTRGTEMP,R2,DISCYCLE,GAS,ENERGE,HISCURVE,HEATCURVE,R2_TARGET,HEADTEMP,MIDTEMP,TAILTEMP,AVGTEMP,STDVTEMP,MAXTEMP,TEMP_CURVE from V_Track_Material where ZONE_CODE>=5000  and DISCHARGE_TIME<sysdate-30/24/60");
	/*sql = s("insert into TB_PRODUCT select FCENO,TRACK_ID,PLAN_ID,SLAB_ID,FCEROW,STEELGRADE,SLAB_THK,SLAB_WID,SLAB_LEN,COIL_THK,COIL_WID,COIL_LEN,SLAB_WGT,COIL_WGT,CHARGE_TIME,DISCHARGE_TIME,INTIME1,INTIME2,INTIME3,INTIME4,TEMP_UP,TEMP_DN,TEMP_CT,TEMP_AV,TEMP_DT,CHARGETEMP,SLABTRGTEMP,R2,DISCYCLE,GAS,ENERGE,HISCURVE,HEATCURVE,R2_TARGET,HEADTEMP,MIDTEMP,TAILTEMP,AVGTEMP,STDVTEMP,R2TCurve,MAXTEMP,TEMP_CURVE,(TC11+TC12)/2,(TC21+TC22)/2,(TC31+TC32)/2,TC41,TC42 from V_Track_Material where ZONE_CODE>=5000 and DISCHARGE_TIME<=sysdate-1/24/60*5");
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);*/

	/*sql = s("delete from TB_L3_PDI  WHERE PLATEID in (select PLAN_ID from Track_Material  where ZONE_CODE>=5000)");
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);*/
	int i = 0;
	sql = s("select * from  TRACK_MATERIAL where ZONE_CODE>=5000");
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	i = rs->GetRecordCount();
	if (i > 5)
	{
		sql = s("delete from Track_Material  where ZONE_CODE>=5000 and DISCHARGE_TIME<=sysdate-1/24/60*45");
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
	}




}

void  HTKMsgLooper::Recorde_FCE_Para_Log(int Fce_No, Database& dba)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
		return;
	}

	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;

	int i = 0;
	float TC[5][11];

	TC[1][0] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TRecycleUL", Fce_No));  //设定值
	TC[1][1] = ReadTagLong(s("FCE_TEMP_SCAN%d.TPreBUL", Fce_No));
	TC[1][2] = ReadTagLong(s("FCE_TEMP_SCAN%d.TPreBUR", Fce_No));
	TC[1][3] = ReadTagLong(s("FCE_TEMP_SCAN%d.TPreBDL", Fce_No));
	TC[1][4] = ReadTagLong(s("FCE_TEMP_SCAN%d.TPreBDR", Fce_No));
	TC[1][5] = ReadTagDouble(s("FCE_TEMP_SCAN%d.FuelPreUp", Fce_No));  //煤气量
	TC[1][6] = ReadTagDouble(s("FCE_TEMP_SCAN%d.AirPreUp", Fce_No));   //空气量
	TC[1][7] = ReadTagDouble(s("FCE_PARAM_SCAN%d.PreUpRatio", Fce_No));  //空燃比
	TC[1][8] = 0.01 * ReadTagLong(s("FCE_TEMP_SCAN%d.SSpare1", Fce_No));  //空燃比设定
	TC[1][9] = ReadTagDouble(s("FCE_PARAM_SCAN%d.FSpare4", Fce_No));    // 残氧量
	TC[1][10] = ReadTagLong(s("FCE_TEMP_SCAN%d.CtlModePreUp", Fce_No));   //一二级设定


	TC[2][0] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TRecycleUR", Fce_No));
	TC[2][1] = ReadTagLong(s("FCE_TEMP_SCAN%d.TFirBUL", Fce_No));
	TC[2][2] = ReadTagLong(s("FCE_TEMP_SCAN%d.TFirBUR", Fce_No));
	TC[2][3] = ReadTagLong(s("FCE_TEMP_SCAN%d.TFirBDL", Fce_No));
	TC[2][4] = ReadTagLong(s("FCE_TEMP_SCAN%d.TFirBDR", Fce_No));
	TC[2][5] = ReadTagDouble(s("FCE_TEMP_SCAN%d.FuelFirUp", Fce_No));  //煤气量
	TC[2][6] = ReadTagDouble(s("FCE_TEMP_SCAN%d.AirFirUp", Fce_No));   //空气量
	TC[2][7] = ReadTagDouble(s("FCE_PARAM_SCAN%d.FirUpRatio", Fce_No));  //空燃比
	TC[2][8] = 0.01 * ReadTagLong(s("FCE_TEMP_SCAN%d.SSpare2", Fce_No));  //空燃比设定
	TC[2][9] = ReadTagDouble(s("FCE_PARAM_SCAN%d.FSpare5", Fce_No));    // 残氧量
	TC[2][10] = ReadTagLong(s("FCE_TEMP_SCAN%d.CtlModeFirUp", Fce_No));   //一二级设定

	TC[3][0] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TRecycleDL", Fce_No));
	TC[3][1] = ReadTagLong(s("FCE_TEMP_SCAN%d.TSecBUL", Fce_No));
	TC[3][2] = ReadTagLong(s("FCE_TEMP_SCAN%d.TSecBUR", Fce_No));
	TC[3][3] = ReadTagLong(s("FCE_TEMP_SCAN%d.TSecBDL", Fce_No));
	TC[3][4] = ReadTagLong(s("FCE_TEMP_SCAN%d.TSecBDR", Fce_No));
	TC[3][5] = ReadTagDouble(s("FCE_TEMP_SCAN%d.FuelSecUp", Fce_No));  //煤气量
	TC[3][6] = ReadTagDouble(s("FCE_TEMP_SCAN%d.AirSecUp", Fce_No));   //空气量
	TC[3][7] = ReadTagDouble(s("FCE_PARAM_SCAN%d.SecUpRatio", Fce_No));  //空燃比
	TC[3][8] = 0.01 * ReadTagLong(s("FCE_TEMP_SCAN%d.SSpare3", Fce_No));  //空燃比设定
	TC[3][9] = ReadTagDouble(s("FCE_PARAM_SCAN%d.FSpare6", Fce_No));    // 残氧量
	TC[3][10] = ReadTagLong(s("FCE_TEMP_SCAN%d.CtlModeSecUp", Fce_No));   //一二级设定

	TC[4][0] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TRecycleDR", Fce_No));
	TC[4][1] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TSoakUL", Fce_No));
	TC[4][2] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TSoakUR", Fce_No));
	TC[4][3] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TSoakBDL", Fce_No));
	TC[4][4] = ReadTagDouble(s("FCE_TEMP_SCAN%d.TSoakBDR", Fce_No));
	TC[4][5] = ReadTagDouble(s("FCE_TEMP_SCAN%d.FuelSockUpC", Fce_No));  //煤气量
	TC[4][6] = ReadTagDouble(s("FCE_TEMP_SCAN%d.AirSockUpC", Fce_No));   //空气量
	TC[4][7] = ReadTagDouble(s("FCE_PARAM_SCAN%d.SoakUpCRatio", Fce_No));  //空燃比
	TC[4][8] = 0.01 * ReadTagLong(s("FCE_TEMP_SCAN%d.SSpare4", Fce_No));  //空燃比设定
	TC[4][9] = ReadTagDouble(s("FCE_PARAM_SCAN%d.FSpare7", Fce_No));    // 残氧量
	TC[4][10] = ReadTagLong(s("FCE_TEMP_SCAN%d.CtlModeSoakUpC", Fce_No));   //一二级设定
	for (i = 1; i <= 4; i++)
	{
		TC[i][7] = max(TC[i][7], -10.0);
		TC[i][7] = min(TC[i][7], 10.0);
		TC[i][8] = max(TC[i][8], -10.0);
		TC[i][8] = min(TC[i][8], 10.0);
		//dba.BeginTrans("dba.udl");
		sql = s("insert into FCE_TEMP_LOG%d values(%d,%d,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.2f,%.2f,%.3f,0,%.0f,sysdate)", i, Fce_No, i, TC[i][1], TC[i][2], TC[i][3], TC[i][4], (TC[i][1] + TC[i][2]) / 2, TC[i][0], TC[i][5], TC[i][6], TC[i][7], TC[i][8], TC[i][9], TC[i][10]);
		//ALARM(AL_INFO, 1002, true, sql);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
		//dba.CommitTrans("dba.udl");
	}

	Fce_Temp_Log_Num = Fce_Temp_Log_Num + 1;

	if (Fce_Temp_Log_Num >= 60)
	{
		for (i = 1; i <= 4; i++)
		{
			sql = s("insert into FCE_TEMP_HIS_LOG(select min(FCENO),min(HEATSECT),avg(TF_UP_A),avg(TF_UP_B),avg(TF_DN_A),avg(TF_DN_B),avg(TF_AVG),avg(TF_SET),avg(Q_GAS),avg(Q_AIR),avg(KM),avg(KM_SET),avg(O2),avg(STATUS),avg(MDLAUTO),max(CREATTIME) from  FCE_TEMP_LOG%d)", i);
			//ALARM(AL_INFO, 1002, true, sql);
			cmd = dba.CreateCommand();
			cmd->CommandText = (_bstr_t)sql;
			cmd->Execute(NULL, 0, adCmdText);

			sql = s("delete from FCE_TEMP_LOG%d", i);
			//ALARM(AL_INFO, 1002, true, sql);
			cmd = dba.CreateCommand();
			cmd->CommandText = (_bstr_t)sql;
			cmd->Execute(NULL, 0, adCmdText);
		}
		Fce_Temp_Log_Num = 0;
		sql = s("delete from FCE_TEMP_HIS_LOG where CREATTIME<sysdate-90");
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
	}

}


void  HTKMsgLooper::SaveTempHisCurve(Database& dba)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	//Database	dba1("dba.udl");
	FormatString	s;
	const char* sql;
	const char* sql2;
	const char* sql1;
	_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_CommandPtr		cmd2;
	_RecordsetPtr	rs;
	_RecordsetPtr	rs1;

	//char TEMP_AV[30];

	char SLAB_ID[30];

	RECORDS_DATA        mid;
	Records             sd;
	int len = 0;
	ALARM(AL_INFO, 1004, s("开始存储温度曲线数据"));

	sql1 = s("select * from V_TRACK_MATERIAL where ZONE_CODE < 5000 and ZONE_CODE >= 4000 and INTIME4>5");
	cmd1 = dba.CreateCommand();
	cmd1->CommandText = (_bstr_t)sql1;
	rs1 = cmd1->Execute(NULL, 0, adCmdText);
	int fileLen = 0;
	while (!rs1->adoEOF)
	{
		strcpy(SLAB_ID, (const char*)(_bstr_t)(rs1->GetCollect("SLAB_ID")));
		long DataSize = rs1->GetFields()->GetItem("HEATCURVE")->ActualSize;
		if (DataSize > 0)
		{
			unsigned long* row_len;
			unsigned long objsize;
			fileLen = rs1->GetFields()->GetItem("HEATCURVE")->ActualSize;
			_variant_t varBlob = rs1->GetFields()->GetItem("HEATCURVE")->GetChunk(fileLen);
			char* pBuf = NULL;
			SafeArrayAccessData(varBlob.parray, (void**)&pBuf);
			memcpy(&mid, pBuf, fileLen);
			sd.SetDataBuff(&mid);
			len = sd.GetLength();
			memset(&pBuf, 0x00, sizeof(pBuf));
			memset(&mid, 0x00, sizeof(mid));
		}
		else  len = 0;
		if ((int)rs1->Collect["TC_UP"] > 600)
		{
			if (len > 0 && (int)(sd[len - 1]["INTIME"]) == (int)rs1->Collect["INFCETIME"])
			{
				len = len - 1;
			}
			sd[len]["INTIME"] = (int)rs1->Collect["INFCETIME"];
			sd[len]["TEMP_AV"] = (int)rs1->Collect["TEMP_AV"];
			sd[len]["TEMP_UP"] = (int)rs1->Collect["TEMP_UP"];
			sd[len]["TEMP_CT"] = (int)rs1->Collect["TEMP_CT"];
			sd[len]["TEMP_DN"] = (int)rs1->Collect["TEMP_DN"];
			sd[len]["TC_UP"] = (int)rs1->Collect["TC_UP"];
			sd[len]["TC_DN"] = (int)rs1->Collect["TC_DN"];
			sd[len]["XPOS"] = (int)rs1->Collect["XPOS"];
		}

		rs = dba.OpenRecordset(s("SELECT * FROM TRACK_MATERIAL where SLAB_ID= '%s'", SLAB_ID));
		rs->GetFields()->GetItem("HEATCURVE")->AppendChunk(Blob((void*)sd.GetDataBuff(), sd.GetDataSize()));	   //加入BLOB类型的数据
		rs->Update();


		//pBuf = NULL;
		rs1->MoveNext();
	}
	rs->Close();
	rs1->Close();

}


bool HTKMsgLooper::CanBeamWalkOnChargePri(Database& dba, int FceNo)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString	s;
	const char* sql;
	const char* sql2;
	const char* sql1;
	_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_CommandPtr		cmd2;
	_RecordsetPtr	rs;
	_RecordsetPtr	rs1;

	int cnt = 0;
	int Charge_Snap = 5000;  //最后一块坯后沿位置
	int SLAB_WID = 2000;
	try
	{
		sql = s("select nvl(YPOS-SLAB_WID,5000) as Charge_Snap,SLAB_WID from track_material where zone_code=4000 and fceno=%d order by ypos-slab_wid", FceNo);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		rs = cmd->Execute(NULL, 0, adCmdText);
		while (!rs->adoEOF)
		{
			Charge_Snap = (int)rs->Collect["Charge_Snap"];
			SLAB_WID = (int)rs->Collect["SLAB_WID"];
			break;
		}

		int SlabGap = ReadTagLong(s("F%d_WalkB.LSPARE3", FceNo)); //板坯间距
		int L1_Charge_Snap = ReadTagLong(s("F%d_WalkB.LSPARE2", FceNo)); //炉前空位

		//SlabGap = min(SlabGap, 600);
		SlabGap = max(SlabGap, 50);

		float Charge_Slab_Wid = ReadTagDouble(s("F%d_WalkB.FSPARE1", FceNo));  //炉前板坯宽度
		if (Charge_Slab_Wid > 100.0)  SLAB_WID = (int)Charge_Slab_Wid; //装钢板坯宽度

		int extraSpace = max(SLAB_WID * 2 / 3.0f, SLAB_WID - 600);  //最大悬空距离
		//extraSpace = ReadTagLong(s("extraSpace%d", FceNo));
		//if (L1_Charge_Snap - SlabGap - SLAB_WID >= -extraSpace)   //装炉空位大，不步进
		if (FceNo == 4) extraSpace = SLAB_WID;
		int IsHaveSpace = 0;
		if (L1_Charge_Snap - SlabGap >= extraSpace) IsHaveSpace = 1;
		IsHaveSpace = ReadTagLong(s("F%d_WalkB.Flags", FceNo)); //炉前空位
		if (IsHaveSpace == 1)   //装炉空位大，不步进		
		{
			//ALARM(AL_INFO, 1002, true, s("%d#炉已到达最大装钢空位，装炉优先情况下不可以再平移步进梁，等待装钢！", FceNo));
			return false;
		}
		else     //装炉空位小，步进
		{
			//ALARM(AL_INFO, 1002, true, s("%d#炉装炉空位小，装炉优先情况下，可以平移步进梁！", FceNo));
			return true;
		}

	}
	catch (_com_error& e)
	{
		ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));
		return false;
	}
}

void  HTKMsgLooper::SetBeamWalk(Database& dba, int FceNo, int Status)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString	s;
	const char* sql;
	const char* sql2;
	const char* sql1;
	_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_CommandPtr		cmd2;
	_RecordsetPtr	rs;
	_RecordsetPtr	rs1;

	int beamMode = 0; // 0--装炉优先 或者 1--出炉优先
	int cnt = 0;
	beamMode = ReadTagLong(s("beamMode%d", FceNo));

	if (beamMode == 1)
	{
		BeamWalkForward(dba, FceNo, Status);
		return;
	}
	else
	{
		try
		{
			sql = s("select  count(*) from track_material where zone_code=4000 and fceno=%d", FceNo);
			cmd = dba.CreateCommand();
			cmd->CommandText = (_bstr_t)sql;
			rs = cmd->Execute(NULL, 0, adCmdText);
			while (!rs->adoEOF)
			{
				cnt = (int)(rs->GetCollect(0l));
				break;
			}
			if (cnt > 0)
			{
				//没有到达最大装钢空位，还可以走步进梁


				if (CanBeamWalkOnChargePri(dba, FceNo))
				{
					BeamWalkForward(dba, FceNo, Status);
				}
				else
				{
					WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 0);
					WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
				}
			}
			else
			{
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 0);
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
			}
		}
		catch (_com_error& e)
		{
			ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));
		}
	}

}

void  HTKMsgLooper::BeamWalkForward(Database& dba, int FceNo, int Status)
{
	if (dba.IsConnected() == false)
	{
		ALARM(AL_WARNING, 1003, true, "数据库连接已断开,重新连接。。。");
		dba.Connect("dba.udl");
	}
	FormatString	s;
	const char* sql;
	const char* sql2;
	const char* sql1;
	_CommandPtr		cmd;
	_CommandPtr		cmd1;
	_CommandPtr		cmd2;
	_RecordsetPtr	rs;
	_RecordsetPtr	rs1;

	try
	{
		int DisCharge_Snap = FceLen;
		int SLAB_THK = 0;
		sql = s("select nvl(YPOS,46500) as DisCharge_Snap,nvl(SLAB_THK,0) as SLAB_THK from track_material where zone_code=4000 and fceno=%d order by YPOS desc", FceNo);
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		rs = cmd->Execute(NULL, 0, adCmdText);
		while (!rs->adoEOF)
		{
			DisCharge_Snap = (int)rs->Collect["DisCharge_Snap"];
			SLAB_THK = (int)rs->Collect["SLAB_THK"];
			break;
		}
		int DisLaser_Signal1 = ReadTagLong(s("F%d_WalkB.DisLaser_Signal1", FceNo));
		int DisLaser_Signal2 = ReadTagLong(s("F%d_WalkB.DisLaser_Signal2", FceNo));
		int MinDisSnap = ReadTagLong(s("MinDisSnap%d", FceNo));
		//激光检测器没亮，而且最靠近出炉门的板坯未走到激光检测器的位置
		if ((DisLaser_Signal1 + DisLaser_Signal2 == 0))  //出炉激光检测器没亮,没有检测到钢坯
		{
			ALARM(AL_INFO, 1002, true, s("%d#炉出炉激光检测器没亮,没有检测到钢坯", FceNo));
			if (DisCharge_Snap < FceLen - MinDisSnap)
			{
				ALARM(AL_INFO, 1002, true, s("%d#炉板坯位置数据未到出钢位，设置步进梁前进", FceNo));
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 1);
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
			}
			else
			{
				if (Status == 0)
				{
					ALARM(AL_INFO, 1002, true, s("%d#炉出炉激光检测器没亮，钢坯位置数据已到出钢位，步进梁停止前进", FceNo));
					WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 0);
					WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
				}
				else
				{
					if (SLAB_THK > 160)
					{
						ALARM(AL_INFO, 1002, true, s("%d#炉出炉激光检测器没亮，厚钢坯，即使钢坯位置数据已到出钢位，仍设置步进梁前进", FceNo));
						WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 1);
						WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
					}
					else
					{
						ALARM(AL_INFO, 1002, true, s("%d#炉出炉激光检测器没亮，薄钢坯，钢坯位置数据已到出钢位，步进梁停止前进", FceNo));
						WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 0);
						WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
					}

				}

			}

			/*if (Status == 1)
			{
				ALARM(AL_INFO, 1002, true, s("步进完成后，%d#炉出炉激光检测器没亮，设置步进梁前进", FceNo));
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 1);
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
			}
			else
			{

				ALARM(AL_INFO, 1002, true, s("%d#炉出炉激光检测器没亮，而且最靠近出炉门的板坯未走到激光检测器的位置，设置步进梁前进", FceNo));
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 1);
				WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);
			}*/

		}
		else
		{
			if (DisLaser_Signal1 + DisLaser_Signal2 > 0) ALARM(AL_INFO, 1002, true, s("%d#炉出炉激光检测器亮，步进梁停止前进", FceNo));
			if (DisCharge_Snap >= FceLen - MinDisSnap) ALARM(AL_INFO, 1002, true, s("%d#炉钢坯到达出钢位，步进梁停止前进", FceNo));
			WriteTagLong(s("FCE%d_DATA.Walk_Beam_Running_En", FceNo), 0);
			WriteTagLong(s("FCE%d_DATA.Walk_Beam_Cyclic_En", FceNo), 1);

		}


	}
	catch (_com_error& e)
	{
		ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));
	}
}
//FormatString select_TRACK_MATERIAL_exisit(int FceNo)
//{
//	FormatString	s00slabId;
//	FormatString	s;
//	//bool suuccessfulFlag = false;
//	Database	dba("dba.udl");
//	const char*		sql;
//	const char*  returnstr;
//	_CommandPtr		cmd;
//	_RecordsetPtr	rs;
//	//char 		slabId[24];
//	int    cnt = 0;
//	sql = s("SELECT * FROM (SELECT SLAB_ID FROM TRACK_MATERIAL WHERE FCENO = %d AND ZONE_CODE = 3000 ORDER BY EXHT2_TIME DESC) WHERE ROWNUM =1", FceNo);
//	ALARM(AL_INFO, 1004, true, sql);
//
//	cmd = dba.CreateCommand();
//	cmd->CommandText = (_bstr_t)sql;
//
//	cmd->Execute(NULL, 0, adCmdText);
//	rs = cmd->Execute(NULL, 0, adCmdText);
//	cnt = rs->GetRecordCount();
//
//	if (cnt > 0) {
//		//strcpy(slabId, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
//		s00slabId = (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID"));
//		ALARM(AL_INFO, 1004, true, s("TRACK_MATERIAL存在数据"));
//	}
//
//	return s00slabId;
//}


/*
	更新出钢序列信息

*/
void  HTKMsgLooper::updateDischargeSequence(Database& dba)
{
	//Database		dba("dba.udl");
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	//const char*		sql, *sql1;
	//_CommandPtr		cmd, cmd1;
	//_RecordsetPtr	rs, rs1;
	//ALARM(AL_INFO, 1002, true, s("P_REFRESH_DISSEQ 更新 DISCHARGE SEQUENCE 数据"));
	/*sql = s("P_REFRESH_DISSEQ");
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->CommandType = adCmdStoredProc;
	cmd->Execute(NULL, 0, adCmdStoredProc);*/
}



void HTKMsgLooper::Tel_PDS_4207_Multis(Database& dba)
{
	//TRY_BLOCK_BEGIN();
	Message			Msg;
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	Tel_2406  Tel_Data;
	Tel_4207_PDI	ReplyMes;
	int count = 0;
	int FceNo1 = 0;
	int FceNo2 = 0;
	int FceRow1 = 0;
	int FceRow2 = 0;
	int YPOS1 = 0;
	int YPOS2 = 0;
	int POS_ = 0;
	char SLAB_ID1[30];
	char SLAB_ID2[30];


	//查序列最前两块坯料
	//sql = s("SELECT * FROM V_DISCHARGELIST_MILPREF WHERE FLAG=5 ORDER BY INSEQ，DISPOS ASC");
	sql = s("SELECT * FROM V_DISCHARGELIST_MILPREF WHERE FLAG=5");
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	ALARM(AL_INFO, 1002, sql);
	while (!rs->adoEOF)
	{
		if (count == 0) {
			strcpy(SLAB_ID1, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
			FceNo1 = (int)rs->GetCollect("FCENO");
			FceRow1 = (int)rs->GetCollect("FCEROW");
			YPOS1 = (int)rs->GetCollect("DISPOS");
			YPOS1 = 52000 - YPOS1;
		}

		if (count == 1) {
			strcpy(SLAB_ID2, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
			FceNo2 = (int)rs->GetCollect("FCENO");
			FceRow2 = (int)rs->GetCollect("FCEROW");
			YPOS2 = (int)rs->GetCollect("DISPOS");
			YPOS2 = 52000 - YPOS2;
			break;
		}
		count = count + 1;
	}
	if (count == 0)
	{
		return;
	}
	if (YPOS2 >= YPOS1) {
		POS_ = YPOS2 - YPOS1;
	}
	else {
		POS_ = YPOS1 - YPOS2;
	}
	if (FceNo1 == FceNo2) {
		if (FceRow1 != FceRow2) {
			//双出钢
			Tel_PDS_4207_Double(dba, SLAB_ID1, SLAB_ID2);
			//更新是否要钢信号FLAG
			sql = s("UPDATE TRACK_MATERIAL SET FLAG=1 WHERE SLAB_ID IN('%s','%s')", SLAB_ID1, SLAB_ID2);
			ALARM(AL_INFO, 1002, sql);
			WriteTagString("NEXTDISSLAB", SLAB_ID1);
			WriteTagString("NEXTDISSLAB2", SLAB_ID2);
		}
		else if (FceRow1 == FceRow2) {
			//单出钢
			Tel_PDS_4207(dba, SLAB_ID1);
			sql = s("UPDATE TRACK_MATERIAL SET FLAG=1 WHERE SLAB_ID='%s'", SLAB_ID1);
			ALARM(AL_INFO, 1002, sql);
			WriteTagString("NEXTDISSLAB", SLAB_ID1);
		}

		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
	}
	else {
		ALARM(AL_INFO, 1002, "数据不同炉");
	}

}


/* 单炉双道抽钢设定 */
void HTKMsgLooper::Tel_PDS_4207_Double(Database& dba, char* SlabNo1, char* SlabNo2)
{
	Message			Msg;
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	Tel_4207_PDI			ReplyMes;
	sql = s("SELECT SLAB_ID,PLAN_ID,FCEROW,SLABTRGTEMP,FCENO,SLAB_LEN,SLAB_WID FROM TRACK_MATERIAL WHERE SLAB_ID='%s' AND ZONE_CODE=4000 ORDER BY YPOS DESC,FCEROW ASC", SlabNo1);

	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;

	rs = cmd->Execute(NULL, 0, adCmdText);
	ReplyMes.messageId = 4207;
	ReplyMes.messageLength = sizeof(ReplyMes);
	ReplyMes.messageCounter = sizeof(ReplyMes);
	//ReplyMes.slabId = 0;
	//ReplyMes.plateId->targetTemp = 0.0;
	ReplyMes.dischargeTime = 0.0;
	//ReplyMes.dischargeOk= 0;
	ReplyMes.dischargeOk = 1;

	ALARM(AL_INFO, 1004, true, s("查找炉内指定出炉钢坯%s信息", SlabNo1));
	int cnt = 0;
	int FCENO = 0;
	int FCEROW1 = 0;
	int FCEROW2 = 0;
	int SLAB_WID1 = 0;
	int SLAB_WID2 = 0;
	int SLAB_LEN = 0;
	cnt = rs->GetRecordCount();
	if (cnt <= 0)
	{
		ALARM(AL_INFO, 1004, true, s(" 未找到炉内指定出炉钢坯%s信息", SlabNo1));
		sprintf(ReplyMes.slabId, "%s", "");
		sprintf(ReplyMes.plateId, "");
		ReplyMes.dischargeTime = 999;
		FCENO = 0;
		FCEROW1 = 0;
		SLAB_WID1 = 0;
		SLAB_LEN = 0;
	}
	else
	{
		while (!rs->adoEOF)
		{
			strcpy(ReplyMes.slabId, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
			strcpy(ReplyMes.plateId, (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
			ReplyMes.dischargeTime = (int)rs->GetCollect("SLABTRGTEMP");
			FCENO = (int)rs->GetCollect("FCENO");
			FCEROW1 = (int)rs->GetCollect("FCEROW");
			SLAB_WID1 = (int)rs->GetCollect("SLAB_WID");
			SLAB_LEN = (int)rs->GetCollect("SLAB_LEN");
			break;
		}

		ALARM(AL_INFO, 1004, true, s("向PT发送4207电文-即将出炉钢坯%s信息", SlabNo1));
		Msg.SetId(EVENT_MILL_PACING);
		Msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
		Msg.Send("PDS");

	}
	sql = s("SELECT SLAB_ID,PLAN_ID,FCEROW,SLABTRGTEMP,FCENO,SLAB_LEN,SLAB_WID FROM TRACK_MATERIAL WHERE SLAB_ID='%s' AND ZONE_CODE=4000 ORDER BY YPOS DESC,FCEROW ASC", SlabNo2);

	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;

	rs = cmd->Execute(NULL, 0, adCmdText);
	ReplyMes.messageId = 4207;
	ReplyMes.messageLength = sizeof(ReplyMes);
	ReplyMes.messageCounter = sizeof(ReplyMes);
	//ReplyMes.slabId = 0;
	//ReplyMes.plateId->targetTemp = 0.0;
	ReplyMes.dischargeTime = 0.0;
	//ReplyMes.dischargeOk= 0;
	ReplyMes.dischargeOk = 1;

	ALARM(AL_INFO, 1004, true, s("查找炉内指定出炉钢坯%s信息", SlabNo2));
	cnt = rs->GetRecordCount();
	if (cnt <= 0)
	{
		ALARM(AL_INFO, 1004, true, s(" 未找到炉内指定出炉钢坯%s信息", SlabNo2));
		sprintf(ReplyMes.slabId, "%s", "");
		sprintf(ReplyMes.plateId, "");
		ReplyMes.dischargeTime = 999;
		FCENO = 0;
		FCEROW1 = 0;
		SLAB_WID2 = 0;
		SLAB_LEN = 0;
	}
	else
	{
		while (!rs->adoEOF)
		{
			strcpy(ReplyMes.slabId, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
			strcpy(ReplyMes.plateId, (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
			ReplyMes.dischargeTime = (int)rs->GetCollect("SLABTRGTEMP");
			FCENO = (int)rs->GetCollect("FCENO");
			FCEROW1 = (int)rs->GetCollect("FCEROW");
			SLAB_WID2 = (int)rs->GetCollect("SLAB_WID");
			SLAB_LEN = (int)rs->GetCollect("SLAB_LEN");
			break;
		}
		ALARM(AL_INFO, 1004, true, s("向PT发送4207电文-即将出炉钢坯%s信息", SlabNo2));
		Msg.SetId(EVENT_MILL_PACING);
		Msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
		Msg.Send("PDS");

	}
	int LongSlab = ReadTagLong("LongSlab");
	Message msg;
	Tel_PHF203			ReplyMds;

	short   msgId = 0;
	short	telLength = 0;
	short	furNo = FCENO;
	short	rowNo = 3;
	short	width1 = 0;
	short	gap = 0;
	short	flag = 0;
	short	width2 = 0;
	TimeStamp			TNow;
	char				sTemp[64];
	memset(&ReplyMds, 0x00, sizeof(ReplyMds));
	TNow.Now();

	memset(sTemp, 0x00, sizeof(sTemp));
	CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMds), NULL, 4, sTemp);
	sprintf(ReplyMds.Len, "%s", sTemp);
	ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMds.Len));
	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", "PHF203");
	CSPLITSTR::PadRightBlank(6, sTemp);
	sprintf(ReplyMds.TelID, "%s", sTemp);
	sprintf(ReplyMds.SendDate, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
	sprintf(ReplyMds.SendTime, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
	sprintf(ReplyMds.Sender, "%s", "PH");
	sprintf(ReplyMds.Receiver, "%s", "F2");
	sprintf(ReplyMds.FunctionCode, "%s", "D");

	ReplyMds.msgId = msgId;
	ReplyMds.telLength = sizeof(ReplyMds);
	ReplyMds.furNo = furNo;
	ReplyMds.rowNo = rowNo;
	//根据炉号列号修改宽度
	if (FCEROW1 == 1 && FCEROW2 == 2)
	{
		ReplyMds.width1 = SLAB_WID1;
		ReplyMds.width2 = SLAB_WID2;
	}
	else if (FCEROW1 == 2 && FCEROW2 == 1)
	{
		ReplyMds.width1 = SLAB_WID2;
		ReplyMds.width2 = SLAB_WID1;
	}
	else
	{
		ReplyMds.width1 = 0;
		ReplyMds.width2 = 0;
	}
	if (SLAB_LEN >= LongSlab) flag = 1;
	else flag = 0;
	ReplyMds.flag = flag;
	ReplyMds.gap = 50;
	//.修改激光过线值给宝信L2
	if (furNo == 1 || furNo == 2 || furNo == 3) {
		ReplyMds.gap = ReadTagLong(s("FCE%d_READ.FSPARE23", furNo));
	}
	ReplyMds.Ext = 0x0a;
	//if (ReplyMes.dischargeOk == 1) {
	ALARM(AL_INFO, 1002, true, s("准备完出炉设定电文=%d，准备发送到BXL2", FCENO));
	msg.SetId(EVENT_FORCE_DISCHARGE);
	msg.AddParam("TelData", &ReplyMds, sizeof(ReplyMds));
	msg.Send("MDS");

}

//
void HTKMsgLooper::Tel_PDS_4207(Database& dba, char* SlabNo)
{
	//TRY_BLOCK_BEGIN();
	Message			Msg;
	FormatString	s;
	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	Tel_4207_PDI			ReplyMes;
	sql = s("SELECT SLAB_ID,PLAN_ID,FCEROW,SLABTRGTEMP,FCENO,SLAB_LEN,SLAB_WID FROM TRACK_MATERIAL WHERE SLAB_ID='%s' AND ZONE_CODE=4000 ORDER BY YPOS DESC,FCEROW ASC", SlabNo);

	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;

	rs = cmd->Execute(NULL, 0, adCmdText);
	ReplyMes.messageId = 4207;
	ReplyMes.messageLength = sizeof(ReplyMes);
	ReplyMes.messageCounter = sizeof(ReplyMes);
	//ReplyMes.slabId = 0;
	//ReplyMes.plateId->targetTemp = 0.0;
	ReplyMes.dischargeTime = 0.0;
	//ReplyMes.dischargeOk= 0;
	ReplyMes.dischargeOk = 1;

	ALARM(AL_INFO, 1004, true, s("查找炉内指定出炉钢坯%s信息", SlabNo));
	int cnt = 0;
	int FCENO = 0;
	int FCEROW = 0;
	int SLAB_WID = 0;
	int SLAB_LEN = 0;
	cnt = rs->GetRecordCount();
	if (cnt <= 0)
	{
		ALARM(AL_INFO, 1004, true, s(" 未找到炉内指定出炉钢坯%s信息", SlabNo));
		sprintf(ReplyMes.slabId, "%s", "");
		sprintf(ReplyMes.plateId, "");
		ReplyMes.dischargeTime = 999;
		FCENO = 0;
		FCEROW = 0;
		SLAB_WID = 0;
		SLAB_LEN = 0;
	}
	else
	{
		while (!rs->adoEOF)
		{
			strcpy(ReplyMes.slabId, (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
			strcpy(ReplyMes.plateId, (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
			ReplyMes.dischargeTime = (int)rs->GetCollect("SLABTRGTEMP");
			FCENO = (int)rs->GetCollect("FCENO");
			FCEROW = (int)rs->GetCollect("FCEROW");
			SLAB_WID = (int)rs->GetCollect("SLAB_WID");
			SLAB_LEN = (int)rs->GetCollect("SLAB_LEN");
			break;
		}


		//ReplyMes.dischargeOk = ReadTagLong(s("FCE%d_READ.Laser%dStatus", FCENO, FCEROW));
		//if (ReplyMes.dischargeOk==1) {
		ALARM(AL_INFO, 1004, true, s("向PT发送4207电文-即将出炉钢坯%s信息", SlabNo));
		Msg.SetId(EVENT_MILL_PACING);
		Msg.AddParam("TelData", &ReplyMes, sizeof(ReplyMes));
		Msg.Send("PDS");
		//}
		int LongSlab = ReadTagLong("LongSlab");


		Message msg;
		Tel_PHF203			ReplyMds;

		short   msgId = 0;
		short	telLength = 0;
		short	furNo = FCENO;
		short	rowNo = FCEROW;
		short	width1 = SLAB_WID;
		short	gap = 0;
		short	flag = 0;
		short	width2 = 0;
		TimeStamp			TNow;
		char				sTemp[64];
		memset(&ReplyMds, 0x00, sizeof(ReplyMds));
		TNow.Now();

		memset(sTemp, 0x00, sizeof(sTemp));
		CSPLITSTR::AddLeftZeroStr(sizeof(ReplyMds), NULL, 4, sTemp);
		sprintf(ReplyMds.Len, "%s", sTemp);
		ALARM(AL_INFO, 1004, true, s("-------------------%s=%s", sTemp, ReplyMds.Len));
		memset(sTemp, 0x00, sizeof(sTemp));
		sprintf(sTemp, "%s", "PHF203");
		CSPLITSTR::PadRightBlank(6, sTemp);
		sprintf(ReplyMds.TelID, "%s", sTemp);
		sprintf(ReplyMds.SendDate, "%s", s("%d%02d%02d", TNow.Year(), TNow.Month(), TNow.Day()));
		sprintf(ReplyMds.SendTime, "%s", s("%02d%02d%02d", TNow.Hour(), TNow.Minute(), TNow.Second()));
		sprintf(ReplyMds.Sender, "%s", "PH");
		sprintf(ReplyMds.Receiver, "%s", "F2");
		sprintf(ReplyMds.FunctionCode, "%s", "D");

		ReplyMds.msgId = msgId;
		ReplyMds.telLength = sizeof(ReplyMds);
		ReplyMds.furNo = furNo;
		ReplyMds.rowNo = rowNo;
		//根据炉号列号修改宽度
		if (rowNo == 1)
		{
			ReplyMds.width1 = SLAB_WID;
			ReplyMds.width2 = 0;
		}
		else if (rowNo == 2)
		{
			ReplyMds.width1 = 0;
			ReplyMds.width2 = SLAB_WID;
		}
		else
		{
			ReplyMds.width1 = 0;
			ReplyMds.width2 = 0;
		}
		if (SLAB_LEN >= LongSlab) flag = 1;
		else flag = 0;
		ReplyMds.flag = flag;
		ReplyMds.gap = 50;
		//.修改激光过线值给宝信L2
		if (furNo == 1 || furNo == 2 || furNo == 3) {
			ReplyMds.gap = ReadTagLong(s("FCE%d_READ.FSPARE23", furNo));
		}
		ReplyMds.Ext = 0x0a;
		//if (ReplyMes.dischargeOk == 1) {
		ALARM(AL_INFO, 1002, true, s("准备完出炉设定电文=%d，准备发送到BXL2", FCENO));
		msg.SetId(EVENT_FORCE_DISCHARGE);
		msg.AddParam("TelData", &ReplyMds, sizeof(ReplyMds));
		msg.Send("MDS");

		WriteTagString("NEXTDISSLAB", ReplyMes.slabId);
		//}
	}

}

void HTKMsgLooper::Check_ChargeTel(Database& dba)
{
	FormatString s;


	int i = 0;
	int j = 0;

	for (i = 1; i <= 3; i++)
	{
		for (j = 1; j <= 2; j++)
		{
			char	SLABNO[20];
			ReadTagString(s("SLABNO%d%d", i, j), SLABNO, sizeof(SLABNO));

			char	Charge_LastTime[32];
			ReadTagString(s("ChargeTime%d", i), Charge_LastTime, sizeof(Charge_LastTime));
			TimeStamp  LastChargeTime(Charge_LastTime);

			float dT_Dis;
			TimeStamp t;
			__int64 T_ChargeTime;
			char	Charge_ThisTime[32];
			T_ChargeTime = t.Now();
			dT_Dis = t - LastChargeTime;
			sprintf(Charge_ThisTime, "%s", TimeStamp(T_ChargeTime).ToString(false));
			//ALARM(AL_INFO, 1004, true, SLABNO);
			if (strcmp(SLABNO, "#") && dT_Dis >= 3)  //有异常未处理钢坯
			{
				ALARM(AL_INFO, 1004, true, s("发现未处理装钢数据"));
				Tel_F2PH03 Tel_Data;
				char				sTemp[64];
				memset(&Tel_Data, 0x00, sizeof(Tel_Data));
				sprintf(Tel_Data.TelID, "%s", "F2PH03");
				sprintf(Tel_Data.Sender, "%s", "F2");
				sprintf(Tel_Data.SendDate, "%s", "00000000");
				sprintf(Tel_Data.Receiver, "%s", "00000000");

				sprintf(Tel_Data.slabNo, "%s", SLABNO);
				Tel_Data.distanceX = ReadTagLong(s("DISTANCE%d%d", i, j));
				Tel_Data.furNo = i;
				Tel_Data.rowNo = j;
				Tel_Data.flag = ReadTagLong(s("CHARGETEMP%d%d", i, j));


				try
				{
					const char* sql;
					_CommandPtr		cmd;
					_RecordsetPtr	rs;
					int    cnt = 0;
					sql = s("SELECT PLAN_ID FROM TRACK_MATERIAL WHERE PLAN_ID ='%s' and zone_code=4000", SLABNO);
					//ALARM(AL_INFO, 1004, true, sql);
					cmd = dba.CreateCommand();
					cmd->CommandText = (_bstr_t)sql;
					rs = cmd->Execute(NULL, 0, adCmdText);
					cnt = rs->GetRecordCount();

					if (cnt <= 0)
					{
						ALARM(AL_INFO, 1004, true, s("发现需要补充处理的装钢数据"));
						Receive_ReChargeTel(dba, Tel_Data);
					}
					else
					{
						ALARM(AL_INFO, 1004, true, s("TRACK_MATERIAL存在此%s", SLABNO));
					}
				}
				catch (_com_error& e)
				{
					ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char* ()));
				}
				WriteTagString(s("SLABNO%d%d", i, j), "#");
				WriteTagString(s("ChargeTime%d", i), Charge_ThisTime);
			}

		}
	}
}

void HTKMsgLooper::Receive_ReChargeTel(Database& dba, Tel_F2PH03 Tel_Data)
{

	TimeStamp			TNow;
	Message			Msg;
	FormatString s;


	char	sTemp[64];
	char	planid[20];
	TNow.Now();


	/*memset(sTemp, 0x00, sizeof(sTemp));
	memcpy(sTemp, Tel_Data.slabNo, sizeof(Tel_Data.slabNo));
	sprintf(Tel_Data.slabNo, "%s", sTemp);
	CSPLITSTR::PadRightBlank(14, Tel_Data.slabNo);
	CSPLITSTR::trim_r(Tel_Data.slabNo);*/


	ALARM(AL_INFO, 1004, true, s("补充处理装钢数据实绩 %d  %d  %d  %d   %s", Tel_Data.furNo, Tel_Data.rowNo, Tel_Data.distanceX, Tel_Data.flag, Tel_Data.slabNo));


	const char* sql;
	_CommandPtr		cmd;
	_RecordsetPtr	rs;
	int    cnt = 0;
	int IsHaveL3PDI = 0;
	char* slab_steel_mark, * plate_id;
	//sql = s("SELECT * FROM TB_L3_PDI WHERE SLABID ='%s' order by RECEIVETIME desc", Tel_Data.slabNo);
	//20240628-lyh
	//sql = s("SELECT * FROM TB_L3_PDI WHERE PLATEID ='%s' order by RECEIVETIME desc", Tel_Data.slabNo);
	sql = s("SELECT * FROM SB_L3_PDI WHERE PLATEID ='%s' order by RECEIVETIME desc", Tel_Data.slabNo);
	//ALARM(AL_INFO, 1004, true, sql);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	//cmd->Execute(NULL, 0, adCmdText);
	rs = cmd->Execute(NULL, 0, adCmdText);
	Tel_TB_L3_PDI SLabInfo;
	memset(&SLabInfo, 0x00, sizeof(SLabInfo));
	SLabInfo.SLABWIDTH = 1600;
	//ALARM(AL_INFO, 1004, true, "0001");
	while (!rs->adoEOF)
	{
		//if (Tel_Data.slabNo != NULL)
		//	sprintf(SLabInfo.SLABID, "%s", Tel_Data.slabNo);
		//else
		//	sprintf(SLabInfo.SLABID, "%s", "#");
		//20240628-lyh
		if (Tel_Data.slabNo != NULL)
			sprintf(SLabInfo.PLATEID, "%s", Tel_Data.slabNo);
		else
			sprintf(SLabInfo.PLATEID, "%s", "#");

		if (rs->GetCollect("SLABSTEELMARK").vt != VT_NULL)
			sprintf(SLabInfo.SLABSTEELMARK, "%s", (const char*)(_bstr_t)rs->GetCollect("SLABSTEELMARK"));
		else
			sprintf(SLabInfo.SLABSTEELMARK, "%s", "#");

		//if (rs->GetCollect("PLATEID").vt != VT_NULL)
		//	sprintf(SLabInfo.PLATEID, "%s", (const char*)(_bstr_t)rs->GetCollect("PLATEID"));
		//else
		//	sprintf(SLabInfo.PLATEID, "%s", "#");
		//20240628-lyh
		if (rs->GetCollect("SLABID").vt != VT_NULL)
			sprintf(SLabInfo.SLABID, "%s", (const char*)(_bstr_t)rs->GetCollect("SLABID"));
		else
			sprintf(SLabInfo.SLABID, "%s", "#");

		SLabInfo.SLABLENGTH = (float)rs->GetCollect("SLABLENGTH");
		SLabInfo.SLABTHICKNESS = (float)rs->GetCollect("SLABTHICKNESS");
		SLabInfo.SLABWIDTH = (float)rs->GetCollect("SLABWIDTH");
		SLabInfo.SLABWEIGHT = (float)rs->GetCollect("SLABWEIGHT");
		SLabInfo.ROLLTHICK = (float)rs->GetCollect("ROLLTHICK");
		SLabInfo.ROLLWIDTH = (float)rs->GetCollect("ROLLWIDTH");
		SLabInfo.ROLLLENGTH = (float)rs->GetCollect("ROLLLENGTH");
		/*	SLabInfo.SLABLENGTH = (float)rs->GetCollect("SLABLENGTH") / 10;
			SLabInfo.SLABTHICKNESS = (float)rs->GetCollect("SLABTHICKNESS") / 1000;
			SLabInfo.SLABWIDTH = (float)rs->GetCollect("SLABWIDTH") / 1000;
			SLabInfo.SLABWEIGHT = (float)rs->GetCollect("SLABWEIGHT") / 10;
			SLabInfo.ROLLTHICK = (float)rs->GetCollect("ROLLTHICK") / 1000;
			SLabInfo.ROLLWIDTH = (float)rs->GetCollect("ROLLWIDTH") / 1000;
			SLabInfo.ROLLLENGTH = (float)rs->GetCollect("ROLLLENGTH") / 1000;*/
		sprintf(SLabInfo.SLABPRODTIME, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLABPRODTIME")));
		IsHaveL3PDI = 1;
		//ALARM(AL_INFO, 1004, true, "0002");
		break;
	}

	//sql = s("delete from TRACK_MATERIAL  where SLAB_ID ='%s'", Tel_Data.slabNo);
	//20240628-lyh
	sql = s("delete from TRACK_MATERIAL  where PLAN_ID ='%s'", Tel_Data.slabNo);
	//ALARM(AL_INFO, 1004, true, sql);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	cmd->Execute(NULL, 0, adCmdText);

	sql = s("SELECT * FROM TRACK_MATERIAL WHERE FCENO =%d and FCEROW=%d  and zone_code=4000 order by YPOS", Tel_Data.furNo, Tel_Data.rowNo);
	//ALARM(AL_INFO, 1004, true, sql);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	//cmd->Execute(NULL, 0, adCmdText);
	rs = cmd->Execute(NULL, 0, adCmdText);
	cnt = rs->GetRecordCount();
	int  YPOS = 0;
	int  YPOS_END = 0;
	int SLAB_WID = 1600;
	int dPos = 0;
	while (!rs->adoEOF)
	{
		YPOS = (int)rs->GetCollect("YPOS");
		SLAB_WID = (int)rs->GetCollect("SLAB_WID");

		YPOS_END = YPOS - SLAB_WID;
		dPos = SLabInfo.SLABWIDTH + 50 - YPOS_END;
		ALARM(AL_INFO, 1004, true, s("%d  %d  %d  %d", SLAB_WID, YPOS, YPOS_END, dPos));
		if (dPos >= 0)
		{
			sql = s("update TRACK_MATERIAL set YPOS=YPOS+%d where FCENO =%d  and zone_code=4000 ", dPos, Tel_Data.furNo);
			ALARM(AL_INFO, 1004, true, sql);
			cmd = dba.CreateCommand();
			cmd->CommandText = (_bstr_t)sql;
			cmd->Execute(NULL, 0, adCmdText);
			ALARM(AL_INFO, 1004, true, "0003");
		}
		break;
	}
	//ALARM(AL_INFO, 1004, true, "0004");
	Tel_Data.distanceX = SLabInfo.SLABWIDTH;
	if (IsHaveL3PDI == 0)
	{
		ALARM(AL_INFO, 1004, true, s("钢坯%s没有L3 PDI 信息，采用默认值", Tel_Data.slabNo));
		//sql = s("Insert into TRACK_MATERIAL(FCENO, FCEROW,YPOS,SLAB_ID) Values(%d,%d,%d,'%s')",
		sprintf(planid, "%s", s("%02d%02d%02d%02d%02d", TNow.Month(), TNow.Day(), TNow.Hour(), TNow.Minute(), TNow.Second()));
		sql = s("Insert into TRACK_MATERIAL(FCENO, FCEROW,YPOS,PLAN_ID,SLAB_ID) Values(%d,%d,%d,'%s','%s')",
			Tel_Data.furNo, Tel_Data.rowNo, Tel_Data.distanceX, Tel_Data.slabNo, planid);
	}
	else
	{
		sql = s("Insert into TRACK_MATERIAL(FCENO, FCEROW,YPOS,SLAB_ID,PLAN_ID,STEELGRADE,SLAB_THK,SLAB_WID,SLAB_LEN,SLAB_WGT,COIL_THK,COIL_WID,COIL_LEN,CHARGETEMP) Values(%d,%d,%d,'%s','%s','%s',%f,%f,%f,%f,%f,%f,%f,%d)",
			//Tel_Data.furNo, Tel_Data.rowNo, Tel_Data.distanceX, Tel_Data.slabNo, SLabInfo.PLATEID, SLabInfo.SLABSTEELMARK, SLabInfo.SLABTHICKNESS, SLabInfo.SLABWIDTH, SLabInfo.SLABLENGTH, SLabInfo.SLABWEIGHT, SLabInfo.ROLLTHICK, SLabInfo.ROLLWIDTH, SLabInfo.ROLLLENGTH);
			 //20240628-lyh
			Tel_Data.furNo, Tel_Data.rowNo, Tel_Data.distanceX, SLabInfo.SLABID, SLabInfo.PLATEID, SLabInfo.SLABSTEELMARK, SLabInfo.SLABTHICKNESS, SLabInfo.SLABWIDTH, SLabInfo.SLABLENGTH, SLabInfo.SLABWEIGHT, SLabInfo.ROLLTHICK, SLabInfo.ROLLWIDTH, SLabInfo.ROLLLENGTH, Tel_Data.flag);
	}

	try
	{
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
		//ALARM(AL_INFO, 1004, true, "0005");
		ALARM(AL_INFO, 1004, true, s("入炉实绩数据存储成功"));
	}
	catch (_com_error& e)
	{
		ALARM(AL_INFO, 1004, true, sql);
		sql = s("insert into TB_HMILOG(MESSAGE,METHODNAME,METHODDESC) values('发现组坯号%s重复，请手动修改空出该组坯号','%s','%s')",
			SLabInfo.SLABID, "MES", "接收装钢完成电文");
		cmd = dba.CreateCommand();
		cmd->CommandText = (_bstr_t)sql;
		cmd->Execute(NULL, 0, adCmdText);
		//ALARM(AL_INFO, 1002, true, s("错误=%s", e.Description().operator char * ()));
	}

	const char* sql1;
	_CommandPtr		cmd1;
	sql1 = s("P_CREATE_GROUP_ID");
	cmd1 = dba.CreateCommand();
	cmd1->CommandText = (_bstr_t)sql1;
	cmd1->CommandType = adCmdStoredProc;
	cmd1->Execute(NULL, 0, adCmdStoredProc);

	sql = s("SELECT SLAB_ID,PLAN_ID FROM TRACK_MATERIAL WHERE PLAN_ID = '%s'", Tel_Data.slabNo);
	cmd = dba.CreateCommand();
	cmd->CommandText = (_bstr_t)sql;
	rs = cmd->Execute(NULL, 0, adCmdText);
	while (!rs->adoEOF)
	{
		sprintf(SLabInfo.SLABID, "%s", (const char*)(_bstr_t)(rs->GetCollect("SLAB_ID")));
		sprintf(SLabInfo.PLATEID, "%s", (const char*)(_bstr_t)(rs->GetCollect("PLAN_ID")));
		break;
	}

	ALARM(AL_INFO, 1002, true, s("板坯装炉完成，向轧线发送装炉电文=%s %s", SLabInfo.SLABID, SLabInfo.PLATEID));
	Tel_4205_PDI			ReplyPds;

	memset(&ReplyPds, 0x00, sizeof(ReplyPds));
	ReplyPds.messageId = 4205;
	ReplyPds.messageLength = sizeof(Tel_4205_PDI);
	ReplyPds.messageCounter = 0;
	//20240628-lyh
	//sprintf(ReplyPds.slabId, "%s", Tel_Data.slabNo);

	memset(sTemp, 0x00, sizeof(sTemp));
	//sprintf(sTemp, "%s", Tel_Data.slabNo);
	//20240628-lyh
	sprintf(sTemp, "%s", SLabInfo.SLABID);
	CSPLITSTR::PadRightBlank(24, sTemp);
	sprintf(ReplyPds.slabId, "%s", sTemp);

	memset(sTemp, 0x00, sizeof(sTemp));
	sprintf(sTemp, "%s", SLabInfo.PLATEID);
	CSPLITSTR::PadRightBlank(18, sTemp);
	sprintf(ReplyPds.plateId, "%s", sTemp);
	ALARM(AL_INFO, 1004, true, "0007");
	ReplyPds.furnaceNo = Tel_Data.furNo;
	ReplyPds.furnaceRow = Tel_Data.rowNo;
	ReplyPds.measuredWeight = SLabInfo.SLABWEIGHT;

	Message msg2;
	msg2.SetId(EVENT_CHARGE_COMPLETE);
	msg2.AddParam("TelData", &ReplyPds, sizeof(ReplyPds));
	msg2.Send("PDS");

	//refreshDischargeSequenceVar(dba);
}