#pragma once
#include <entt/entt.hpp>
#include "game_grid.hpp"

class System {


public:

	System(entt::registry& r, GameGrid& g)
		: registry(r)
		, gameGrid(g)
	{};
  virtual ~System() = default;

  // make this class abstract
	virtual void update(float dT) = 0;

protected:

	entt::registry& registry;
	GameGrid& gameGrid;	
};
