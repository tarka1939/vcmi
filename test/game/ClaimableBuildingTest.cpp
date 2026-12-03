/*
 * ClaimableBuildingTest.cpp, part of VCMI engine
 *
 * Authors: listed in file AUTHORS in main folder
 *
 * License: GNU General Public License v2.0 or later
 * Full text of license available in license.txt file, in main folder
 *
 */
#include "StdInc.h"

#include "../../lib/mapObjects/CRewardableObject.h"
#include "../../lib/rewardable/Configuration.h"

namespace test
{

/// Covers choice of resources that owner of a claimed building gets at the start of a week
class ClaimableBuildingTest : public ::testing::Test
{
public:
	Rewardable::VisitInfo makeReward(int gold, int daysPassed = 0, Rewardable::EEventType type = Rewardable::EEventType::EVENT_FIRST_VISIT)
	{
		Rewardable::VisitInfo info;
		info.visitType = type;
		info.limiter.daysPassed = daysPassed;
		info.reward.resources[EGameResID::GOLD] = gold;
		return info;
	}

	Rewardable::Configuration config;
};

TEST_F(ClaimableBuildingTest, noRewardsGiveNothing)
{
	EXPECT_FALSE(CRewardableObject::getClaimIncome(config, 8).nonZero());
}

TEST_F(ClaimableBuildingTest, firstVisitResourcesAreUsed)
{
	config.info.push_back(makeReward(500));
	EXPECT_EQ(CRewardableObject::getClaimIncome(config, 8)[EGameResID::GOLD], 500);
}

TEST_F(ClaimableBuildingTest, rewardWithoutResourcesIsSkipped)
{
	config.info.push_back(makeReward(0));
	config.info.push_back(makeReward(300));
	EXPECT_EQ(CRewardableObject::getClaimIncome(config, 8)[EGameResID::GOLD], 300);
}

TEST_F(ClaimableBuildingTest, otherEventsAreIgnored)
{
	config.info.push_back(makeReward(900, 0, Rewardable::EEventType::EVENT_ALREADY_VISITED));
	config.info.push_back(makeReward(900, 0, Rewardable::EEventType::EVENT_GUARDED));
	EXPECT_FALSE(CRewardableObject::getClaimIncome(config, 8).nonZero());
}

// like Water Wheel: 1000 gold from day 8, else 500
TEST_F(ClaimableBuildingTest, limiterOfDaysPassedIsRespected)
{
	config.info.push_back(makeReward(1000, 8));
	config.info.push_back(makeReward(500));

	EXPECT_EQ(CRewardableObject::getClaimIncome(config, 8)[EGameResID::GOLD], 1000);
	EXPECT_EQ(CRewardableObject::getClaimIncome(config, 15)[EGameResID::GOLD], 1000);
	EXPECT_EQ(CRewardableObject::getClaimIncome(config, 7)[EGameResID::GOLD], 500);
}

}
