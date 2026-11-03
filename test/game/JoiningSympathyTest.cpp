/*
 * JoiningSympathyTest.cpp, part of VCMI engine
 *
 * Authors: listed in file AUTHORS in main folder
 *
 * License: GNU General Public License v2.0 or later
 * Full text of license available in license.txt file, in main folder
 *
 */
#include "StdInc.h"

#include "../mock/mock_IGameInfoCallback.h"

#include "../../lib/CCreatureHandler.h"
#include "../../lib/GameLibrary.h"
#include "../../lib/GameSettings.h"
#include "../../lib/json/JsonNode.h"
#include "../../lib/mapObjects/CGCreature.h"
#include "../../lib/mapObjects/CGHeroInstance.h"

namespace test
{
using namespace ::testing;

class JoiningSympathyCallbackMock : public IGameInfoCallbackMock
{
public:
	std::unique_ptr<GameSettings> settings;

	const IGameSettings & getSettings() const override
	{
		return *settings;
	}
};

/// Covers sympathy of wandering creatures towards a hero, which is a part of their decision to join
class JoiningSympathyTest : public Test
{
public:
	// Creatures and heroes are taken from the game data
	const CreatureID pikeman = CreatureID(0);
	const CreatureID halberdier = CreatureID(1); // upgrade of Pikeman
	const CreatureID archer = CreatureID::ARCHER; // same faction as Pikeman, but another upgrade line
	const CreatureID imp = CreatureID::IMP; // Inferno
	const CreatureID peasant = CreatureID(139); // neutral faction
	const HeroTypeID castleHero = HeroTypeID(0); // Orrin, Knight
	const HeroTypeID infernoHero = HeroTypeID(48); // first Inferno hero

	NiceMock<JoiningSympathyCallbackMock> cb;
	std::shared_ptr<CGCreature> neutral;
	std::shared_ptr<CGHeroInstance> hero;

	void SetUp() override
	{
		setFactionBonus(0);

		neutral = std::make_shared<CGCreature>(&cb);
		neutral->ID = Obj::MONSTER;
		neutral->subID = pikeman;

		hero = std::make_shared<CGHeroInstance>(&cb);
		hero->ID = Obj::HERO;
		hero->setHeroType(castleHero);
	}

	void setFactionBonus(int bonus)
	{
		cb.settings = std::make_unique<GameSettings>();
		cb.settings->loadBase(LIBRARY->engineSettings()->getFullConfig());
		cb.settings->addOverride(EGameSettings::CREATURES_JOINING_SAME_FACTION_BONUS, JsonNode(bonus));
	}

	void setNeutral(CreatureID creature)
	{
		neutral->subID = creature;
	}

	void addToArmy(CreatureID creature, TQuantity count)
	{
		hero->setCreature(hero->getFreeSlot(), creature, count);
	}
};

TEST_F(JoiningSympathyTest, testDataIsAsExpected)
{
	EXPECT_TRUE(pikeman.toCreature()->isMyDirectUpgrade(halberdier.toCreature()));
	EXPECT_FALSE(pikeman.toCreature()->isMyDirectOrIndirectUpgrade(archer.toCreature()));
	EXPECT_FALSE(archer.toCreature()->isMyDirectOrIndirectUpgrade(pikeman.toCreature()));

	EXPECT_EQ(pikeman.toCreature()->getFactionID(), FactionID::CASTLE);
	EXPECT_EQ(archer.toCreature()->getFactionID(), FactionID::CASTLE);
	EXPECT_EQ(imp.toCreature()->getFactionID(), FactionID::INFERNO);
	EXPECT_EQ(peasant.toCreature()->getFactionID(), FactionID::NEUTRAL);

	EXPECT_EQ(hero->getFactionID(), FactionID::CASTLE);
	hero->setHeroType(infernoHero);
	EXPECT_EQ(hero->getFactionID(), FactionID::INFERNO);
}

TEST_F(JoiningSympathyTest, sameFactionBonusIsDisabledByDefault)
{
	EXPECT_EQ(LIBRARY->engineSettings()->getInteger(EGameSettings::CREATURES_JOINING_SAME_FACTION_BONUS), 0);
}

TEST_F(JoiningSympathyTest, emptyArmyGivesNoSympathy)
{
	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);
}

TEST_F(JoiningSympathyTest, unrelatedArmyGivesNoSympathy)
{
	addToArmy(imp, 10);
	addToArmy(peasant, 5);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);
}

TEST_F(JoiningSympathyTest, otherCreatureOfSameFactionIsNotSameKind)
{
	addToArmy(archer, 10);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);
}

TEST_F(JoiningSympathyTest, identicalCreatureGivesSympathy)
{
	addToArmy(pikeman, 3);
	addToArmy(imp, 7);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 1);
}

TEST_F(JoiningSympathyTest, identicalCreatureOverHalfOfArmyGivesMoreSympathy)
{
	addToArmy(pikeman, 8);
	addToArmy(imp, 7);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

TEST_F(JoiningSympathyTest, identicalCreatureExactlyHalfOfArmyGivesBasicSympathy)
{
	addToArmy(pikeman, 5);
	addToArmy(imp, 5);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 1);
}

TEST_F(JoiningSympathyTest, upgradeOfNeutralCreatureGivesSympathy)
{
	addToArmy(halberdier, 3);
	addToArmy(imp, 7);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 1);

	addToArmy(halberdier, 10);
	// 13 out of 20 creatures, in two stacks
	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

TEST_F(JoiningSympathyTest, downgradeOfNeutralCreatureGivesSympathy)
{
	setNeutral(halberdier);

	addToArmy(pikeman, 3);
	addToArmy(imp, 7);
	EXPECT_EQ(neutral->getSympathy(hero.get()), 1);

	hero->clearSlots();
	addToArmy(pikeman, 10);
	addToArmy(imp, 7);
	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

TEST_F(JoiningSympathyTest, allCreaturesOfSameKindAreCountedTogether)
{
	// 4 + 4 of 15 is not enough on its own, but 8 of 15 is more than half
	addToArmy(pikeman, 4);
	addToArmy(halberdier, 4);
	addToArmy(imp, 7);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

TEST_F(JoiningSympathyTest, sameFactionBonusRequiresMatchingFaction)
{
	setFactionBonus(2);
	addToArmy(imp, 10);

	// hero from the same faction as creatures
	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);

	// hero from another faction
	hero->setHeroType(infernoHero);
	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);
}

TEST_F(JoiningSympathyTest, sameFactionBonusIsDisabledWhenZero)
{
	setFactionBonus(0);
	addToArmy(imp, 10);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);
}

TEST_F(JoiningSympathyTest, sameFactionBonusDependsOnHeroFactionNotOnArmy)
{
	setFactionBonus(2);
	setNeutral(imp);
	addToArmy(pikeman, 10);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);

	hero->setHeroType(infernoHero);
	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

TEST_F(JoiningSympathyTest, sameFactionBonusNeverAppliesToNeutralCreatures)
{
	setFactionBonus(2);
	setNeutral(peasant);
	addToArmy(imp, 10);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);

	hero->setHeroType(infernoHero);
	EXPECT_EQ(neutral->getSympathy(hero.get()), 0);
}

TEST_F(JoiningSympathyTest, sameFactionBonusDoesNotRequireAnyCreature)
{
	setFactionBonus(2);

	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

TEST_F(JoiningSympathyTest, sameFactionBonusIsAddedToCreatureSympathy)
{
	setFactionBonus(2);
	addToArmy(pikeman, 10);
	addToArmy(imp, 5);

	// 10 out of 15 creatures are of the same kind, which is 2 without any bonus
	EXPECT_EQ(neutral->getSympathy(hero.get()), 2 + 2);

	hero->setHeroType(infernoHero);
	EXPECT_EQ(neutral->getSympathy(hero.get()), 2);
}

}
