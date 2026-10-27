#include "GameData.h"
#include <iostream>
#include <fstream>

// Calculates the force of gravity based on mass, distance, and the gravity constant.
double calcGravity(double mass, double distance) {
	double grav = (GCONST * mass) / (distance * distance);
	return grav;
}

// TODO: This doesn't work well. * 2300 seems to work but it is likely not the correct constant.
// This calculates a speed vector needed to orbit a body at some location.
Vector2D getOrbitSpeed(Body* toOrbit, Vector2D myLocation) {
	Vector2D n = myLocation - toOrbit->location;
	double velocity = sqrt((GCONST * toOrbit->mass * 2300) / n.magnitude());
	n = Vector2D(-1 * n.y, n.x); // clockwise vector rotation;
	n = n * (1 / n.magnitude());
	n = n * velocity;
	return n;
}

// Calculates the speed vector bodies are causing to a location from their gravity.
Vector2D doGravity(GameState* state, Vector2D location) {
	std::vector<StaticGravBody*> staticGravBodies = state->staticGravBodies;
	std::vector<DynamicGravBody*> dynamicGravBodies = state->dynamicGravBodies;
	Vector2D deltaVec;

	for (auto body : staticGravBodies) {
		Vector2D locVec = body->location - location;
		//if (locVec.magnitude() > 1000) { //
		//	continue;
		//}

		double grav = calcGravity(body->mass, locVec.magnitude());

		// normalize vector
		locVec = locVec * (1 / locVec.magnitude());
		 
		deltaVec = deltaVec + locVec * grav;
	}  
	for (auto body : dynamicGravBodies) {
		Vector2D locVec = body->location - location;
		if (locVec.magnitude() == 0){//or locVec.magnitude() > 1000) {
			continue;
		}

		double grav = calcGravity(body->mass, locVec.magnitude());

		if (locVec.x == 0) { // Sets vector direction
			locVec.x = 0;
		}
		else {
			locVec.x = locVec.x / abs(locVec.x);
		}
		if (locVec.y == 0) {
			locVec.x = 0;
		}
		else {
			locVec.y = locVec.y / abs(locVec.y);
		}

		deltaVec = deltaVec + locVec * grav;
	}
	
	return deltaVec;
}


// checks if a location is within a body.
Body* willCollide(GameState* state, Vector2D location) {
	std::vector<StaticGravBody*> staticGravBodies = state->staticGravBodies;
	std::vector<DynamicGravBody*> dynamicGravBodies = state->dynamicGravBodies;
	for (auto body : staticGravBodies) {
		Vector2D locVec = (body->location+body->speed * state->deltaT) - location;
		if (locVec.magnitude() < body->radius) {
			return body;
		}
	}
	for (auto body : dynamicGravBodies) {
		Vector2D locVec = (body->location + body->speed * state->deltaT) - location;
		if (locVec.magnitude() != 0) {
			if (locVec.magnitude() < body->radius) {
				return body;
			}
		}
	}
	return nullptr;
}

// gets the closest body to a location.
Body* closestToPoint(GameState* state, Vector2D location) {
	Body* toReturn = nullptr;
	double curLowMag = -1;
	std::vector<StaticGravBody*> staticGravBodies = state->staticGravBodies;
	std::vector<DynamicGravBody*> dynamicGravBodies = state->dynamicGravBodies;

	for (auto body : staticGravBodies) {
		// get distance from the bodies surface
		double locVec = (body->location - location).magnitude() - body->radius;

		if (curLowMag == -1 or locVec < curLowMag) {
			toReturn = body;
			curLowMag = locVec;
		}
	}
	for (auto body : dynamicGravBodies) {
		double locVec = (body->location - location).magnitude() - body->radius;
		if (curLowMag == -1 or locVec < curLowMag) {
			toReturn = body;
			curLowMag = locVec;
		}
	}

	return toReturn;
}

// Fills a play area with systems.
void generatePlaySpace(double systemRad, double systemPad, int seed, GameState* state) {
	// Read in needed data
	// Here a great variety of morbid symptoms appear

	// read in body names
	std::vector<std::string> namesList;
	std::ifstream fileStream;
	fileStream.open("BodyNames.txt");
	if (fileStream.is_open()) {
		std::string readInLine;
		while (std::getline(fileStream, readInLine)) {
			namesList.push_back(readInLine);
		}
	}
	else {
		std::cout << "Error could not read file body names\n";
	}
	fileStream.close();

	// Generate the system
	for (double y = -AREASIZE + systemRad; y < AREASIZE; y = y + 2*systemRad + systemPad) {
		for (double x = -AREASIZE + systemRad; x < AREASIZE; x = x + 2*systemRad + systemPad) {
			randSystemAt(Vector2D(x,y), seed++, state, systemRad);
		}
	}
	int bodyCount = (int)state->staticGravBodies.size() + (int)state->dynamicGravBodies.size();
	std::cout << "created " << bodyCount << " bodies\n";

	for (int i = 0; i < bodyCount/4; i++) {
		Body* tiedBody;
		tiedBody = (state->dynamicGravBodies.at(rand() % state->dynamicGravBodies.size()));
		int newID = (int)state->cities.size();
		bool cityFail = false;

		for (auto city : state->cities) {
			if (tiedBody->bodyID == city->getTiedBody()->bodyID) { // check if a city is already using a body;
				cityFail = true;
			}
		}

		std::string cityName = namesList.back();
		namesList.pop_back();
		namesList.insert(namesList.begin(), cityName);
		if (!cityFail) {
			if (i % 2 == 0) { // sets producers and consumers
				state->cities.push_back(new City(1, 1000, newID, tiedBody, cityName));

			}
			else {
				state->cities.push_back(new City(-1, 1000, newID, tiedBody, cityName));
			}
		}
	}

	std::cout << "populated " << (int)state->cities.size() << " cities\n";

	for (int i = 0; i < (int)state->cities.size(); i++) {
		Entity* newCargo = (Entity*) new EntityCargo();
		int bound = AREASIZE * 2;
		newCargo->getNav()->forceLocation(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
		newCargo->getNav()->setDestination(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
		state->entities.push_back((Entity*) newCargo);
	}
	
	Entity* newPirate = (Entity*) new EntityPirate(EntityPirate::AIBehavior::Driveby);
	int bound = AREASIZE * 2;
	newPirate->getNav()->forceLocation(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
	newPirate->getNav()->setDestination(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
	state->entities.push_back((Entity*)newPirate);

	std::cout << "populated " << (int)state->entities.size() << " entities\n";

	state->entityCap = (int)state->entities.size();
}


// Creates a random solar system at a location.
void randSystemAt(Vector2D location, int seed, GameState* state, double systemRadius){
	srand(seed);
	int curRad; int curWeightMod;

	// the core of a solar system
	curRad = rand() % (175 - 75) + 75;
	curWeightMod = rand() % (250 - 10) + 10;

	StaticGravBody* core = new StaticGravBody(location, curRad, curRad * curWeightMod);
	core->bodyType = 's';
	core->bodyID = (int) state->staticGravBodies.size();
	state->staticGravBodies.push_back(core);

	double usedRadius = core->radius + 60;
	int maxPlanets = rand() % 10;
	double spacePerPlanet = (systemRadius - usedRadius) / maxPlanets;
	double maxRad = spacePerPlanet / 2;
	if (maxRad > core->radius) {
		maxRad = core->radius;
	}
	for (int i = 0; i < maxPlanets; i++) {
		usedRadius = randBodyOrbiting(core, seed -= 20, state, usedRadius + (spacePerPlanet/2), maxRad) + 10;
	}
	return;
}

// creates a random dynamic body orbiting another
// returns the radius it actualy used.
double randBodyOrbiting(Body* toOrbit, int seed, GameState* state, double distance, double maxRadius){
	srand(seed);
	double spentDistance;
	int curRad; int curWeightMod;

	curRad = rand() % (int) (maxRadius - 20) + 20;
	curWeightMod = rand() % (15 - 5) + 5;
	float randomTimeComp = (float)(rand() % (10-1) + 1) / 10;

	DynamicGravBody* bod = new DynamicGravBody(Vector2D(toOrbit->location.x + (float) distance, 0), curRad, curRad * curWeightMod, 1, -3.1415, 3.1415, randomTimeComp, (float) distance, (float) distance);
	bod->orbitBody = toOrbit; bod->bodyType = 'p';
	bod->bodyID = (int) state->dynamicGravBodies.size();
	state->dynamicGravBodies.push_back(bod);

	spentDistance = distance + (2 * bod->radius);
	return spentDistance;
}

// Resets the given gamestate and loads new bodies.
// This does not
void resetGameState(GameState* state) {
	std::cout << "reached reset\n";
	state->curState = StageStart;
	state->deltaT = 0;
	state->player->resetPlayer();
	for (auto body : state->staticGravBodies) {
		delete body;
		body = nullptr;
	}
	for (auto body : state->dynamicGravBodies) {
		delete body;
		body = nullptr;
	}
	for (auto entity : state->entities) {
		delete entity;
		entity = nullptr;
	}
	for (auto city : state->cities) {
		delete city;
		city = nullptr;
	}
	for (auto projectile : state->projectiles) {
		delete projectile;
		projectile = nullptr;
	}
	state->dynamicGravBodies.clear();
	state->dynamicGravBodies.shrink_to_fit();
	state->staticGravBodies.clear();
	state->staticGravBodies.shrink_to_fit();
	state->entities.clear();
	state->entities.shrink_to_fit();
	state->cities.clear();
	state->cities.shrink_to_fit();
	state->projectiles.clear();
	state->projectiles.shrink_to_fit();
	state->eventStack.clear();
	state->eventStack.shrink_to_fit();
	state->resetFlag = false;

	std::cout << "state reset\n";
	std::cout << state->dynamicGravBodies.size() << " dbodies\n";
	std::cout << state->staticGravBodies.size() << " sbodies\n";
	std::cout << state->entities.size() << " entities\n";
	std::cout << state->cities.size() << " cities\n";
	std::cout << state->projectiles.size() << " projectiles\n";
}


// Class Definitions

//Playership
bool PlayerShip::lockonClosest(GameState* state, float maxRange) {
	float dist = -1;
	Entity* entToLock = nullptr;
	for (Entity* entity : state->entities) {
		float curDist = (getLocation() - entity->getLocation()).magnitude();
		if (curDist > maxRange and maxRange != 0) {
			continue;
		}
		if ((curDist < dist) or (dist == -1)) {
			entToLock = entity;
		}
	}
	if (entToLock == nullptr) {
		entityLockedOn = nullptr;
		return false;
	}
	entityLockedOn = entToLock;
	return true;
}

//EnemyShip
void EntityPirate::update(GameState* state) {
	if (cleanMe) {
		return;
	}

	// movement
	float dfp = (navHandler.getLocation() - state->player->getLocation()).magnitude();
	Vector2D pte = (state->player->getLocation() - navHandler.getLocation()).normalize(); // player to entity
	switch (currentBehavior) {
	case Reckless:
		if (dfp > 100) {
			navHandler.setDestination(state->player->getLocation() + pte * 100);
		}
		break;
	case Cautious:
		navHandler.setDestination(state->player->getLocation() - pte * 300);
		break;
	case Driveby:
		Vector2D s = state->player->getLocation() + rotateVector2D(pte * 300, 3.1415 / 2);
		navHandler.setDestination(s);
		break;
	}
	navHandler.update(state);

	// attacking
	if ((state->player->getLocation() - navHandler.getLocation()).magnitude() < 500.0) { // if player is close try to attack
		attackTimer -= state->deltaT;
		if (attackTimer <= 0) {
			attackTimer = 0.25;
			//Vector2D playerDir = (state->player->getLocation() - navHandler.getLocation()).normalize();
			float lead = state->player->getSpeed().magnitude();
			Vector2D locSpeed = state->player->getLocation() + ((state->player->getSpeed() * state->deltaT) * lead);
			Vector2D dir = (locSpeed - getLocation()).normalize();
			//Vector2D projSpeed = navHandler.getSpeed() + dir * 1000;
			Vector2D projSpeed = dir * 1000;

			//switch (aimMode)
			state->projectiles.push_back(new Projectile(navHandler.getLocation(), projSpeed, 16, 0.1));
		}
	}
}