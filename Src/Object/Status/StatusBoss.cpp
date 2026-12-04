#include "StatusBoss.h"
#include <cassert>
#include <string>
#include "StatusEnemy.h"

StatusBoss::StatusBoss(void)
	: StatusEnemy::StatusEnemy()
	, action_{}
{
}