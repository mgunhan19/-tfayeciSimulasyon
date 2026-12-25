// Copyright Epic Games, Inc. All Rights Reserved.

#include "VictimAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
	float AdvancePoseTime(const UAnimSequence* Sequence, float Time, float Rate, bool bLoop, float DeltaSeconds)
	{
		if (!Sequence)
		{
			return 0.0f;
		}
		const float Length = FMath::Max(0.01f, Sequence->GetPlayLength());
		const float NewTime = Time + Rate * DeltaSeconds;
		return bLoop ? FMath::Fmod(FMath::Max(0.0f, NewTime), Length) : FMath::Clamp(NewTime, 0.0f, Length);
	}
}

/** Direğe tutunma pozu: kemikler gövde uzayında çözülür, sonra yerel poza geri yazılır */
struct FPoleGripSolver
{
	FCompactPose& Pose;
	const FBoneContainer& Bones;
	TArray<FTransform> CS;
	TArray<int32> Parent;
	TArray<bool> InSubtree;

	explicit FPoleGripSolver(FCompactPose& InPose)
		: Pose(InPose)
		, Bones(InPose.GetBoneContainer())
	{
		const int32 Num = Pose.GetNumBones();
		CS.SetNum(Num);
		Parent.SetNum(Num);
		InSubtree.SetNum(Num);
		for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
		{
			const int32 Index = Bone.GetInt();
			const FCompactPoseBoneIndex Up = Pose.GetParentBoneIndex(Bone);
			Parent[Index] = Up.IsValid() ? Up.GetInt() : INDEX_NONE;
			CS[Index] = Up.IsValid() ? Pose[Bone] * CS[Parent[Index]] : Pose[Bone];
		}
	}

	int32 Find(const FName Name) const
	{
		const int32 MeshIndex = Bones.GetPoseBoneIndexForBoneName(Name);
		return MeshIndex == INDEX_NONE ? INDEX_NONE : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex)).GetInt();
	}

	FVector Pos(int32 Bone) const { return CS[Bone].GetLocation(); }

	void MarkSubtree(int32 Root)
	{
		for (int32 i = 0; i < CS.Num(); ++i)
		{
			InSubtree[i] = (i == Root) || (Parent[i] != INDEX_NONE && InSubtree[Parent[i]]);
		}
	}

	/** Kemiği ve altındaki bütün kemikleri kendi konumu çevresinde döndür */
	void Rotate(int32 Root, const FQuat& Delta)
	{
		if (Root == INDEX_NONE) return;
		MarkSubtree(Root);
		const FVector Pivot = Pos(Root);
		for (int32 i = Root; i < CS.Num(); ++i)
		{
			if (InSubtree[i])
			{
				CS[i].SetLocation(Pivot + Delta.RotateVector(CS[i].GetLocation() - Pivot));
				CS[i].SetRotation((Delta * CS[i].GetRotation()).GetNormalized());
			}
		}
	}

	void Shift(int32 Root, const FVector& Offset)
	{
		if (Root == INDEX_NONE) return;
		MarkSubtree(Root);
		for (int32 i = Root; i < CS.Num(); ++i)
		{
			if (InSubtree[i]) CS[i].AddToTranslation(Offset);
		}
	}

	/** İki kemikli kol/bacak: uç kemik hedefe gider, dirsek/diz BendDir yönüne bükülür */
	void SolveLimb(int32 A, int32 B, int32 C, const FVector& Goal, const FVector& BendDir, float Alpha)
	{
		if (A == INDEX_NONE || B == INDEX_NONE || C == INDEX_NONE) return;
		const FVector PA = Pos(A), PB = Pos(B), PC = Pos(C);
		const float LenA = FVector::Dist(PA, PB);
		const float LenB = FVector::Dist(PB, PC);
		const FVector ToGoal = FMath::Lerp(PC, Goal, Alpha) - PA;
		const FVector Dir = ToGoal.GetSafeNormal();
		const float Reach = FMath::Clamp(static_cast<float>(ToGoal.Size()), FMath::Abs(LenA - LenB) + 1.0f, LenA + LenB - 0.6f);
		if (Dir.IsNearlyZero() || LenA < 1.0f || LenB < 1.0f) return;

		const FVector OldBend = ((PB - PA) - (PC - PA).GetSafeNormal() * FVector::DotProduct(PB - PA, (PC - PA).GetSafeNormal())).GetSafeNormal();
		FVector Bend = FMath::Lerp(OldBend, BendDir.GetSafeNormal(), Alpha);
		Bend = (Bend - Dir * FVector::DotProduct(Bend, Dir)).GetSafeNormal();
		const float CosA = FMath::Clamp((LenA * LenA + Reach * Reach - LenB * LenB) / (2.0f * LenA * Reach), -1.0f, 1.0f);
		const float SinA = FMath::Sqrt(FMath::Max(0.0f, 1.0f - CosA * CosA));
		const FVector NewB = PA + Dir * (LenA * CosA) + Bend * (LenA * SinA);
		const FVector NewC = PA + Dir * Reach;

		Rotate(A, FQuat::FindBetweenVectors(PB - PA, NewB - PA));
		Rotate(B, FQuat::FindBetweenVectors(Pos(C) - Pos(B), NewC - Pos(B)));
	}

	/** Eli direği kavrayacak yöne çevir ve parmakları kapat. Side: sağ el -1, sol el +1 (gövde uzayında X) */
	void GripHand(const TCHAR* Suffix, float Side, float Alpha)
	{
		auto Name = [Suffix](const TCHAR* Bone) { return FName(*FString::Printf(TEXT("%s_%s"), Bone, Suffix)); };
		const int32 Hand = Find(Name(TEXT("hand")));
		const int32 Middle = Find(Name(TEXT("middle_01")));
		const int32 Index = Find(Name(TEXT("index_01")));
		const int32 Pinky = Find(Name(TEXT("pinky_01")));
		if (Hand == INDEX_NONE || Middle == INDEX_NONE || Index == INDEX_NONE || Pinky == INDEX_NONE) return;

		const FQuat Now = FRotationMatrix::MakeFromXZ(Pos(Middle) - Pos(Hand), Pos(Index) - Pos(Pinky)).ToQuat();
		const FQuat Want = FRotationMatrix::MakeFromXZ(FVector(-Side * 0.18f, 1.0f, 0.0f), FVector::UpVector).ToQuat();
		Rotate(Hand, FQuat::Slerp(FQuat::Identity, Want * Now.Inverse(), Alpha));

		static const TCHAR* Fingers[] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		static const float Curl[] = { 38.0f, 52.0f, 34.0f };
		for (const TCHAR* Finger : Fingers)
		{
			for (int32 Joint = 0; Joint < 3; ++Joint)
			{
				const int32 Bone = Find(FName(*FString::Printf(TEXT("%s_%02d_%s"), Finger, Joint + 1, Suffix)));
				Rotate(Bone, FQuat(FVector::UpVector, FMath::DegreesToRadians(Side * Curl[Joint] * Alpha)));
			}
		}
	}

	/** Eli verilen yöne çevir ve parmakları kapat. Fingers: parmakların yönü, Index: serçeden işaret parmağına yön */
	void OrientHand(const TCHAR* Suffix, const FVector& Fingers, const FVector& Index, float Curl, float Alpha)
	{
		auto Name = [Suffix](const TCHAR* Bone) { return FName(*FString::Printf(TEXT("%s_%s"), Bone, Suffix)); };
		const int32 Hand = Find(Name(TEXT("hand")));
		const int32 Middle = Find(Name(TEXT("middle_01")));
		const int32 IndexBone = Find(Name(TEXT("index_01")));
		const int32 Pinky = Find(Name(TEXT("pinky_01")));
		if (Hand == INDEX_NONE || Middle == INDEX_NONE || IndexBone == INDEX_NONE || Pinky == INDEX_NONE || Alpha < 0.001f) return;

		const FQuat Now = FRotationMatrix::MakeFromXZ(Pos(Middle) - Pos(Hand), Pos(IndexBone) - Pos(Pinky)).ToQuat();
		const FQuat Want = FRotationMatrix::MakeFromXZ(Fingers, Index).ToQuat();
		Rotate(Hand, FQuat::Slerp(FQuat::Identity, Want * Now.Inverse(), Alpha));

		const float Side = Suffix[0] == TEXT('r') ? -1.0f : 1.0f;
		const FVector Axis = Index.GetSafeNormal();
		static const TCHAR* Names[] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		static const float Bend[] = { 42.0f, 56.0f, 36.0f };
		for (const TCHAR* Finger : Names)
		{
			for (int32 Joint = 0; Joint < 3; ++Joint)
			{
				Rotate(Find(FName(*FString::Printf(TEXT("%s_%02d_%s"), Finger, Joint + 1, Suffix))),
					FQuat(Axis, FMath::DegreesToRadians(Side * Bend[Joint] * Curl * Alpha)));
			}
		}
	}

	void WriteBack()
	{
		for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
		{
			const int32 Index = Bone.GetInt();
			Pose[Bone] = Parent[Index] == INDEX_NONE ? CS[Index] : CS[Index].GetRelativeTransform(CS[Parent[Index]]);
			Pose[Bone].NormalizeRotation();
		}
	}
};

static void ApplyPoleGrip(FCompactPose& Pose, float Alpha, const FVector& Pole, float Time)
{
	FPoleGripSolver Solver(Pose);
	const float Sway = FMath::Sin(Time * 3.1f);
	const FVector AxisX(1.0f, 0.0f, 0.0f);
	const FVector AxisZ(0.0f, 0.0f, 1.0f);

	// Gövde biraz geriye yaslanır, baş aşağıya, inilecek yere bakar
	Solver.Shift(Solver.Find(TEXT("pelvis")), FVector(0.8f * Sway, -3.0f, 0.0f) * Alpha);
	Solver.Rotate(Solver.Find(TEXT("spine_02")), FQuat(AxisX, FMath::DegreesToRadians(7.0f * Alpha)));
	Solver.Rotate(Solver.Find(TEXT("neck_01")), FQuat(AxisX, FMath::DegreesToRadians(-14.0f * Alpha))
		* FQuat(AxisZ, FMath::DegreesToRadians(-16.0f * Alpha)));

	// Eller üst üste, direğin iki yanından kavrar; inerken hafifçe kayar
	const float Slip = 2.2f * FMath::Sin(Time * 5.0f);
	Solver.SolveLimb(Solver.Find(TEXT("upperarm_r")), Solver.Find(TEXT("lowerarm_r")), Solver.Find(TEXT("hand_r")),
		FVector(Pole.X - 7.5f, Pole.Y - 8.0f, 170.0f + Slip), FVector(-1.0f, -0.1f, -0.9f), Alpha);
	Solver.SolveLimb(Solver.Find(TEXT("upperarm_l")), Solver.Find(TEXT("lowerarm_l")), Solver.Find(TEXT("hand_l")),
		FVector(Pole.X + 7.5f, Pole.Y - 8.0f, 146.0f - Slip), FVector(1.0f, -0.1f, -0.9f), Alpha);
	Solver.GripHand(TEXT("r"), -1.0f, Alpha);
	Solver.GripHand(TEXT("l"), 1.0f, Alpha);

	// Bacaklar direğe sarılır: dizler iki yanda, ayaklar direğin önünde ve arkasında çaprazlanır
	Solver.SolveLimb(Solver.Find(TEXT("thigh_r")), Solver.Find(TEXT("calf_r")), Solver.Find(TEXT("foot_r")),
		FVector(Pole.X - 8.5f, Pole.Y + 7.0f, 38.0f), FVector(-0.8f, 1.0f, 0.15f), Alpha);
	Solver.SolveLimb(Solver.Find(TEXT("thigh_l")), Solver.Find(TEXT("calf_l")), Solver.Find(TEXT("foot_l")),
		FVector(Pole.X + 9.0f, Pole.Y - 5.0f, 27.0f), FVector(0.8f, 1.0f, 0.15f), Alpha);
	Solver.Rotate(Solver.Find(TEXT("foot_r")), FQuat(AxisZ, FMath::DegreesToRadians(-24.0f * Alpha)) * FQuat(AxisX, FMath::DegreesToRadians(-24.0f * Alpha)));
	Solver.Rotate(Solver.Find(TEXT("foot_l")), FQuat(AxisZ, FMath::DegreesToRadians(24.0f * Alpha)) * FQuat(AxisX, FMath::DegreesToRadians(-24.0f * Alpha)));

	Solver.WriteBack();
}

static void ApplyPointing(FCompactPose& Pose, float Alpha, const FVector& Target)
{
	FPoleGripSolver Solver(Pose);
	const int32 Shoulder = Solver.Find(TEXT("upperarm_r"));
	const int32 Elbow = Solver.Find(TEXT("lowerarm_r"));
	const int32 Hand = Solver.Find(TEXT("hand_r"));
	const int32 Middle = Solver.Find(TEXT("middle_01_r"));
	if (Shoulder == INDEX_NONE || Elbow == INDEX_NONE || Hand == INDEX_NONE || Middle == INDEX_NONE) return;

	FVector Dir = (Target - Solver.Pos(Shoulder)).GetSafeNormal();
	Dir.Z = FMath::Clamp(Dir.Z, -0.45, 0.45);
	Dir.Normalize();
	const float ArmLength = FVector::Dist(Solver.Pos(Shoulder), Solver.Pos(Elbow)) + FVector::Dist(Solver.Pos(Elbow), Solver.Pos(Hand));
	Solver.SolveLimb(Shoulder, Elbow, Hand, Solver.Pos(Shoulder) + Dir * ArmLength * 0.97f, FVector(-0.4f, 0.0f, -1.0f), Alpha);
	const FQuat ToDir = FQuat::FindBetweenVectors(Solver.Pos(Middle) - Solver.Pos(Hand), Dir);
	Solver.Rotate(Hand, FQuat::Slerp(FQuat::Identity, ToDir, Alpha));
	Solver.WriteBack();
}

/** Merdivende basamak basamak tırmanma, kediye uzanma, göğüste tutma, çömelme ve merdiveni omuzda taşıma */
static void ApplyCarryPose(FCompactPose& Pose, const FCarryPoseInputs& In)
{
	FPoleGripSolver Solver(Pose);
	const FVector AxisX(1.0f, 0.0f, 0.0f);
	const FVector AxisZ(0.0f, 0.0f, 1.0f);
	const int32 Pelvis = Solver.Find(TEXT("pelvis"));
	const int32 Foot[2] = { Solver.Find(TEXT("foot_r")), Solver.Find(TEXT("foot_l")) };
	const int32 Ball[2] = { Solver.Find(TEXT("ball_r")), Solver.Find(TEXT("ball_l")) };
	if (Pelvis == INDEX_NONE || Foot[0] == INDEX_NONE || Foot[1] == INDEX_NONE || Ball[0] == INDEX_NONE || Ball[1] == INDEX_NONE) return;

	const float L = In.LadderAlpha;
	FVector FootGoal[2] = { Solver.Pos(Foot[0]), Solver.Pos(Foot[1]) };
	const FQuat FootTurn[2] = { Solver.CS[Foot[0]].GetRotation(), Solver.CS[Foot[1]].GetRotation() };

	const float Rung = FCarryPoseInputs::RungStep;
	const float Phase = In.LadderS / (2.0f * Rung);
	// Bir uzuv iki basamak yukarı geçer: turun ilk yarısında hareket eder, ikinci yarısında basar
	auto Step = [Rung](float P, float& OutLift)
	{
		const float Whole = FMath::FloorToFloat(P);
		const float Move = FMath::Min(1.0f, (P - Whole) * 2.0f);
		OutLift = FMath::Sin(Move * PI);
		return 2.0f * Rung * (Whole + FMath::SmoothStep(0.0f, 1.0f, Move));
	};
	auto OnLadder = [&In](float U, float X)
	{
		const float Fly = FMath::SmoothStep(In.FlyStart - 4.0f, In.FlyStart + 20.0f, U);
		return In.LadderBase + In.LadderDir * U + In.LadderNormal * (FCarryPoseInputs::FlyOffset * Fly) + FVector(X, 0.0f, 0.0f);
	};

	float LiftA = 0.0f, LiftB = 0.0f;
	const float StepA = Step(Phase, LiftA);
	const float StepB = Step(Phase + 0.5f, LiftB) - Rung;

	if (L > 0.001f)
	{
		const float U[2] = { StepA, StepB };
		const float Lift[2] = { LiftA, LiftB };
		for (int32 i = 0; i < 2; ++i)
		{
			const FVector Now = Solver.Pos(Foot[i]);
			const float BallAhead = Solver.Pos(Ball[i]).Y - Now.Y;
			FVector Goal = OnLadder(U[i], i == 0 ? -10.5f : 10.5f) + In.LadderNormal * (9.0f * Lift[i]);
			Goal.Y -= BallAhead - 1.5f;
			Goal.Z += Now.Z + (U[i] > 1.0f ? 1.6f : 0.0f);
			FootGoal[i] = FMath::Lerp(Now, Goal, L);
		}
		// Ağırlık basan ayağa geçer, gövde merdivene hafif yaslanır, baş yukarı bakar
		const float Sway = FMath::Sin(Phase * 2.0f * PI);
		Solver.Shift(Pelvis, FVector(2.6f * Sway, 3.0f + 9.0f * In.ReachAlpha, -5.0f) * L);
		Solver.Rotate(Pelvis, FQuat(FVector(0.0f, 1.0f, 0.0f), FMath::DegreesToRadians(-2.5f * Sway * L)));
		Solver.Rotate(Solver.Find(TEXT("spine_02")), FQuat(AxisX, FMath::DegreesToRadians((-7.0f - 9.0f * In.ReachAlpha) * L)));
		Solver.Rotate(Solver.Find(TEXT("neck_01")), FQuat(AxisX, FMath::DegreesToRadians(16.0f * L)));
	}
	if (In.Crouch > 0.001f)
	{
		Solver.Shift(Pelvis, FVector(0.0f, -14.0f, -40.0f) * In.Crouch);
		Solver.Rotate(Solver.Find(TEXT("spine_01")), FQuat(AxisX, FMath::DegreesToRadians(-20.0f * In.Crouch)));
		Solver.Rotate(Solver.Find(TEXT("spine_03")), FQuat(AxisX, FMath::DegreesToRadians(-22.0f * In.Crouch)));
	}
	if (L > 0.001f || In.Crouch > 0.001f)
	{
		static const TCHAR* Thigh[2] = { TEXT("thigh_r"), TEXT("thigh_l") };
		static const TCHAR* Calf[2] = { TEXT("calf_r"), TEXT("calf_l") };
		for (int32 i = 0; i < 2; ++i)
		{
			const float Side = i == 0 ? -1.0f : 1.0f;
			Solver.SolveLimb(Solver.Find(Thigh[i]), Solver.Find(Calf[i]), Foot[i], FootGoal[i],
				FVector(Side * FMath::Lerp(0.3f, 0.6f, L), 1.0f, 0.15f), 1.0f);
			Solver.Rotate(Foot[i], FootTurn[i] * Solver.CS[Foot[i]].GetRotation().Inverse());
		}
	}

	const int32 ArmR[3] = { Solver.Find(TEXT("upperarm_r")), Solver.Find(TEXT("lowerarm_r")), Solver.Find(TEXT("hand_r")) };
	const int32 ArmL[3] = { Solver.Find(TEXT("upperarm_l")), Solver.Find(TEXT("lowerarm_l")), Solver.Find(TEXT("hand_l")) };
	if (ArmR[2] == INDEX_NONE || ArmL[2] == INDEX_NONE) return;

	// Merdivende eller: çapraz el ve ayak birlikte ilerler. Bir kol doluysa sol el yan rayda kayar
	FVector GoalR = Solver.Pos(ArmR[2]), GoalL = Solver.Pos(ArmL[2]);
	FVector BendR(-0.7f, -0.25f, -0.75f), BendL(0.7f, -0.25f, -0.75f);
	const FVector Over = FVector(0.0f, 0.55f, 0.83f);
	const FVector Palm = FVector(0.0f, 0.83f, -0.55f);
	float WeightR = L, WeightL = L;
	FVector FingersR = Over, FingersL = Over, IndexR(1.0f, 0.0f, 0.0f), IndexL(-1.0f, 0.0f, 0.0f);
	float CurlR = 1.0f, CurlL = 1.0f;
	if (L > 0.001f)
	{
		const float Up = 4.0f * Rung;
		const float UL = FMath::Min(StepA + Up, In.TopRung);
		const float UR = FMath::Min(StepB + Up, In.TopRung);
		const FVector ToWrist = -Over * 9.0f - Palm * 3.4f;
		GoalL = OnLadder(UL, 12.0f) + ToWrist + In.LadderNormal * (7.0f * LiftA);
		GoalR = OnLadder(UR, -12.0f) + ToWrist + In.LadderNormal * (7.0f * LiftB);
		CurlL = 1.0f - 0.65f * LiftA;
		CurlR = 1.0f - 0.65f * LiftB;

		const float Rail = FMath::Clamp(FMath::Max(In.CradleRight, In.ReachAlpha), 0.0f, 1.0f);
		if (Rail > 0.001f)
		{
			const FVector OnRail = OnLadder(FMath::Min(In.LadderS + 128.0f, In.TopRung), 21.5f) + FVector(4.5f, -8.0f, -1.0f);
			GoalL = FMath::Lerp(GoalL, OnRail, Rail);
			FingersL = FMath::Lerp(FingersL, FVector(-0.25f, 0.95f, 0.15f), Rail).GetSafeNormal();
			IndexL = FMath::Lerp(IndexL, In.LadderDir, Rail).GetSafeNormal();
			CurlL = FMath::Lerp(CurlL, 1.0f, Rail);
		}
	}

	auto Blend = [](FVector& Goal, FVector& Bend, FVector& Fingers, FVector& Index, float& Curl, float& Weight,
		const FVector& NewGoal, const FVector& NewBend, const FVector& NewFingers, const FVector& NewIndex, float NewCurl, float A)
	{
		Goal = FMath::Lerp(Goal, NewGoal, A);
		Bend = FMath::Lerp(Bend, NewBend, A);
		Fingers = FMath::Lerp(Fingers, NewFingers, A).GetSafeNormal();
		Index = FMath::Lerp(Index, NewIndex, A).GetSafeNormal();
		Curl = FMath::Lerp(Curl, NewCurl, A);
		Weight = FMath::Max(Weight, A);
	};

	const FVector Low = FVector(0.0f, 24.0f, -88.0f) * In.Crouch;
	if (In.CradleRight > 0.001f)
	{
		// Sağ ön kol kedinin altında, avuç yukarı bakar
		Blend(GoalR, BendR, FingersR, IndexR, CurlR, WeightR, FVector(3.0f, 33.0f, 109.0f) + Low, FVector(-1.0f, -0.35f, -0.55f),
			FVector(1.0f, 0.12f, 0.05f), FVector(-0.1f, 1.0f, 0.0f), 0.45f, In.CradleRight);
	}
	if (In.ReachAlpha > 0.001f)
	{
		const FVector Shoulder = Solver.Pos(ArmR[0]);
		const FVector Dir = (In.ReachPoint - Shoulder).GetSafeNormal();
		const FVector Inner = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
		Blend(GoalR, BendR, FingersR, IndexR, CurlR, WeightR, In.ReachPoint - Dir * 13.0f - FVector(0.0f, 0.0f, 3.0f), FVector(-0.6f, 0.0f, -0.9f),
			Dir, (Inner * 0.35f + FVector::UpVector * 0.9f).GetSafeNormal(), 0.4f, In.ReachAlpha);
	}
	if (In.CradleLeft > 0.001f)
	{
		// Sol el önden kediyi sarar
		Blend(GoalL, BendL, FingersL, IndexL, CurlL, WeightL, FVector(9.0f, 42.0f, 121.0f) + Low, FVector(1.0f, -0.2f, -0.6f),
			FVector(-1.0f, 0.1f, 0.05f), FVector(0.05f, 0.1f, 1.0f), 0.5f, In.CradleLeft);
	}
	if (In.Shoulder > 0.001f)
	{
		// Sağ kol basamakların arasından geçer, el öndeki basamağı tutar
		Blend(GoalR, BendR, FingersR, IndexR, CurlR, WeightR, FVector(-25.0f, 33.0f, 122.0f), FVector(-0.5f, -0.3f, -1.0f),
			FVector(0.1f, 0.95f, 0.25f), FVector(0.0f, -0.25f, 0.97f), 1.0f, In.Shoulder);
	}

	Solver.SolveLimb(ArmR[0], ArmR[1], ArmR[2], GoalR, BendR, WeightR);
	Solver.OrientHand(TEXT("r"), FingersR, IndexR, CurlR, WeightR);
	Solver.SolveLimb(ArmL[0], ArmL[1], ArmL[2], GoalL, BendL, WeightL);
	Solver.OrientHand(TEXT("l"), FingersL, IndexL, CurlL, WeightL);
	Solver.WriteBack();
}

/** Pozları iş parçacığında hesaplayan vekil: veriler PreUpdate'te oyun iş parçacığından kopyalanır */
struct FVictimAnimProxy : public FAnimInstanceProxy
{
	FVictimAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	UAnimSequence* Current = nullptr;
	UAnimSequence* Previous = nullptr;
	float CurrentTime = 0.0f;
	float PreviousTime = 0.0f;
	bool bCurrentLoop = false;
	bool bPreviousLoop = false;
	float CurrentWeight = 1.0f;
	float PoleGripAlpha = 0.0f;
	FVector PoleLocal = FVector::ZeroVector;
	float PoleTime = 0.0f;
	float PointAlpha = 0.0f;
	FVector PointLocal = FVector::ZeroVector;
	FCarryPoseInputs Carry;

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

		if (const UVictimAnimInstance* Victim = Cast<UVictimAnimInstance>(InAnimInstance))
		{
			Current = Victim->CurrentSequence;
			Previous = Victim->PreviousSequence;
			CurrentTime = Victim->CurrentTime;
			PreviousTime = Victim->PreviousTime;
			bCurrentLoop = Victim->bCurrentLoop;
			bPreviousLoop = Victim->bPreviousLoop;
			const float Alpha = (Previous && Victim->BlendDuration > KINDA_SMALL_NUMBER)
				? FMath::Clamp(Victim->BlendElapsed / Victim->BlendDuration, 0.0f, 1.0f)
				: 1.0f;
			CurrentWeight = FMath::SmoothStep(0.0f, 1.0f, Alpha);
			PoleGripAlpha = Victim->PoleGripAlpha;
			PoleLocal = Victim->PoleLocal;
			PoleTime = Victim->PoleTime;
			PointAlpha = Victim->PointAlpha;
			PointLocal = Victim->PointLocal;
			Carry = Victim->Carry;
		}
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		const bool bResult = EvaluateClips(Output);
		if (PoleGripAlpha > 0.001f)
		{
			ApplyPoleGrip(Output.Pose, PoleGripAlpha, PoleLocal, PoleTime);
		}
		else if (Carry.IsActive())
		{
			ApplyCarryPose(Output.Pose, Carry);
		}
		else if (PointAlpha > 0.01f)
		{
			ApplyPointing(Output.Pose, PointAlpha, PointLocal);
		}
		return bResult;
	}

	bool EvaluateClips(FPoseContext& Output)
	{
		if (!Current)
		{
			Output.ResetToRefPose();
			return true;
		}

		const FAnimExtractContext CurrentContext(static_cast<double>(CurrentTime), false, FDeltaTimeRecord(), bCurrentLoop);
		if (!Previous || CurrentWeight >= 0.999f)
		{
			Output.ResetToRefPose();
			FAnimationPoseData OutData(Output);
			Current->GetAnimationPose(OutData, CurrentContext);
			return true;
		}

		FPoseContext CurrentPose(Output);
		CurrentPose.ResetToRefPose();
		FAnimationPoseData CurrentData(CurrentPose);
		Current->GetAnimationPose(CurrentData, CurrentContext);

		FPoseContext PreviousPose(Output);
		PreviousPose.ResetToRefPose();
		FAnimationPoseData PreviousData(PreviousPose);
		const FAnimExtractContext PreviousContext(static_cast<double>(PreviousTime), false, FDeltaTimeRecord(), bPreviousLoop);
		Previous->GetAnimationPose(PreviousData, PreviousContext);

		FAnimationPoseData OutData(Output);
		FAnimationRuntime::BlendTwoPosesTogether(CurrentData, PreviousData, CurrentWeight, OutData);
		return true;
	}
};

FAnimInstanceProxy* UVictimAnimInstance::CreateAnimInstanceProxy()
{
	return new FVictimAnimProxy(this);
}

void UVictimAnimInstance::PlayPose(UAnimSequence* Sequence, float StartTime, bool bLoop, float Rate, float BlendTime)
{
	if (!Sequence)
	{
		return;
	}

	PreviousSequence = (BlendTime > 0.0f) ? CurrentSequence : nullptr;
	PreviousTime = CurrentTime;
	PreviousRate = CurrentRate;
	bPreviousLoop = bCurrentLoop;

	CurrentSequence = Sequence;
	CurrentTime = StartTime;
	CurrentRate = Rate;
	bCurrentLoop = bLoop;

	BlendDuration = BlendTime;
	BlendElapsed = 0.0f;
}

void UVictimAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	CurrentTime = AdvancePoseTime(CurrentSequence, CurrentTime, CurrentRate, bCurrentLoop, DeltaSeconds);
	if (PreviousSequence)
	{
		PreviousTime = AdvancePoseTime(PreviousSequence, PreviousTime, PreviousRate, bPreviousLoop, DeltaSeconds);
		BlendElapsed += DeltaSeconds;
		if (BlendElapsed >= BlendDuration)
		{
			PreviousSequence = nullptr;
		}
	}
}
