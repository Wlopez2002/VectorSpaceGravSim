#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <vector>

#include "GameData.h"
#include "Shapes.h"
#include "BSLA.h"

static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;
static SDL_Texture* letterTexture = NULL;

static double WINSCALE;
static int WINLENGTH = 1050;
static int WINHEIGHT = 800;

const bool* key_board_state = SDL_GetKeyboardState(NULL);

bool update(GameState* gameState);
void cleaner(GameState* gameState);
void renderMenu(GameState* gameState);
void renderGame(GameState* gameState);
void renderText(std::string text, int x, int y, int kerning, int FontSize);

Uint64 DTNOW = SDL_GetPerformanceCounter();
Uint64 DTLAST = 0;
SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[])
{
    /* Create the window */
    if (!SDL_CreateWindowAndRenderer("Vector Space", WINLENGTH, WINHEIGHT, SDL_WINDOW_KEYBOARD_GRABBED, &window, &renderer)) {
        SDL_Log("Couldn't create window and renderer: %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetWindowResizable(window, true);
    WINSCALE = (double)WINLENGTH / 1050.0;
    SDL_SetRenderScale(renderer, WINSCALE, WINSCALE);

    SDL_StartTextInput(window);

    /* load resources*/
    SDL_Surface* textBMPSurf = SDL_LoadBMP("Resources/font.bmp");
    letterTexture = SDL_CreateTextureFromSurface(renderer, textBMPSurf);
    if (!letterTexture) {
        SDL_Log("Couldn't load text texture: %s\n", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_DestroySurface(textBMPSurf);

    /* read config */
    // TODO finish
    std::ifstream fileStream;
    fileStream.open("config.txt");
    if (fileStream.is_open()) {
        std::string readInLine;
        while (std::getline(fileStream, readInLine)) {
            std::vector<std::string> lineAsWords;
            std::string curWord = "";
            for (int i = 0; i < readInLine.size(); i++) {
                char curChar = readInLine[i];
                if (curChar == ' ') {
                    lineAsWords.push_back(curWord);
                    curWord = "";
                }
                else {
                    curWord += curChar;
                }
            }
            lineAsWords.push_back(curWord);

            // TODO: fill this out with more options
            // also put this parsing into a function so it doesn't visualy bloat the init
            while (!lineAsWords.empty()) {
                std::string word = lineAsWords[0];
                lineAsWords.erase(lineAsWords.begin());
                if (word == "##") {
                    continue;
                }
                else if (word == "AreaSize") {
                    std::string valueAsString = lineAsWords[0];
                    lineAsWords.erase(lineAsWords.begin());
                    AREASIZE = std::stoi(valueAsString);
                    std::cout << "Setting area size to " << AREASIZE << "\n";
                }
                else if (word == "Gravity") {
                    std::string valueAsString = lineAsWords[0];
                    lineAsWords.erase(lineAsWords.begin());
                    GCONST = std::stod(valueAsString);
                    std::cout << "Setting gravity constant to " << GCONST << "\n";
                }

            }
            std::cout << "\n";
        }
    }

    else {
        std::cout << "Error config file missing or unreadable\n";
    }
    fileStream.close();

    GameState* gameState = new GameState;
    gameState->resetFlag = false;
    gameState->gamePause = false;
    gameState->curState = StageStart;
    gameState->menuSelectorY = 0;
    gameState->seed = ((int)std::time(0)) % 9999999;
    gameState->seedStringBuffer = std::to_string(gameState->seed);
    gameState->debugMode = true;
    gameState->player = new PlayerShip();
    gameState->entityCap = 0;

    gameState->deltaT = 0;
    DTNOW = SDL_GetPerformanceCounter();

    (*appstate) = gameState;
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
    GameState* gameState = static_cast<GameState*> (appstate);
    for (auto body : gameState->staticGravBodies) {
        delete body;
    }
    for (auto body : gameState->dynamicGravBodies) {
        delete body;
    }
    for (auto navObj : gameState->entities) {
        delete navObj;
    }
    for (auto city : gameState->cities) {
        delete city;
    }
    gameState->staticGravBodies.clear();
    gameState->dynamicGravBodies.clear();
    gameState->entities.clear();
    gameState->cities.clear();
    gameState->eventStack.clear();
    delete gameState->player;
    delete gameState;

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_DestroyTexture(letterTexture);
    
}

SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    GameState* gameState = static_cast<GameState*> (appstate);
    if (event->key.key == SDLK_ESCAPE ||
        event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
    }
    if (event->type == SDL_EVENT_WINDOW_RESIZED) {
        SDL_GetWindowSize(window, &WINLENGTH, &WINHEIGHT);
        SDL_SetRenderScale(renderer, WINSCALE, WINSCALE);
    }


    switch (gameState->curState)
    {
    case StageStart:
        if (event->type == SDL_EVENT_KEY_DOWN) {
            if (event->key.key == SDLK_SPACE) {
                switch (gameState->menuSelectorY)
                {
                case 0:
                    gameState->seed = std::stoi(gameState->seedStringBuffer);
                    
                    generatePlaySpace(1000, 500, gameState->seed, gameState);

                    gameState->curState = StagePlay;
                    break;
                case 1:
                    break;
                case 2:
                    gameState->debugMode = !gameState->debugMode;
                    break;
                default:
                    break;
                }

            }
            if (key_board_state[SDL_SCANCODE_W]) {
                gameState->menuSelectorY--;
                if (gameState->menuSelectorY < 0) {
                    gameState->menuSelectorY = 0;
                }
            }
            if (key_board_state[SDL_SCANCODE_S]) {
                gameState->menuSelectorY++;
                if (gameState->menuSelectorY > 2) {
                    gameState->menuSelectorY = 2;
                }
            }
            if (key_board_state[SDL_SCANCODE_BACKSPACE]) {
                switch (gameState->menuSelectorY)
                {
                case 0:
                    break;
                case 1:
                    if (!gameState->seedStringBuffer.empty()) {
                        gameState->seedStringBuffer.pop_back();
                    }
                    break;
                case 2:
                    break;
                default:
                    break;
                }
            }
        }
        if (event->type == SDL_EVENT_TEXT_INPUT) {
            char key = *(event->text.text);
            switch (gameState->menuSelectorY)
            {
            case 0:
                break;
            case 1:
                if (key <= 57 and key >= 48 and gameState->seedStringBuffer.length() < 9) { // the ascii range for numbers and limit the length
                    gameState->seedStringBuffer.push_back(key);
                }
                break;
            case 2:
                break;
            default:
                break;
            }
        }
        break;
    case StagePlay:
        if (gameState->gamePause) {
            if (event->type == SDL_EVENT_KEY_DOWN) {
                if (key_board_state[SDL_SCANCODE_P]) {
                    gameState->gamePause = false;
                    std::cout << "unpause\n";
                }
            }
            return SDL_APP_CONTINUE;
        }

        if (key_board_state[SDL_SCANCODE_Q]) {
            gameState->player->setThrustDir(-1); // TODO: this needs to tell a flag in update to increment thrust
        } else if (key_board_state[SDL_SCANCODE_E]) {
            gameState->player->setThrustDir(1);
        }
        else {
            gameState->player->setThrustDir(0);
        }

        if (key_board_state[SDL_SCANCODE_X]) {
            gameState->player->attemptPickupCargo(gameState);
        }

        if (key_board_state[SDL_SCANCODE_DOWN]) {
            gameState->player->lockonClosest(gameState, 400);
        }
        
        if (event->type == SDL_EVENT_KEY_DOWN) {
            if (key_board_state[SDL_SCANCODE_P]) {
                gameState->gamePause = true;
                std::cout << "pause\n";
            }
        }

        if (event->type == SDL_EVENT_KEY_DOWN) {
            switch (event->key.key)
            {
            case SDLK_SPACE:
                gameState->player->doBrake();
                break;
            default:
                break;
            }
        }
        if (event->type == SDL_EVENT_KEY_UP) {
            switch (event->key.key)
            {
            case SDLK_SPACE:
                gameState->player->unbrake();
                break;
            default:
                break;
            }
        }

        break;
    default:
        break;
    }

    return SDL_APP_CONTINUE;
}

/*
* For input that should not use an event, 
* this will run with every update while in play
*/
void handleInput(void* appstate) {
    GameState* gameState = static_cast<GameState*> (appstate);

    // movement
    Vector2D moveVect(0, 0);
    double pMoveSpeed = gameState->player->getThrust();

    if (key_board_state[SDL_SCANCODE_LEFT]) {
        gameState->player->incrementLockLead(-gameState->deltaT * 100);
    }
    else if (key_board_state[SDL_SCANCODE_RIGHT]) {
        gameState->player->incrementLockLead(gameState->deltaT * 100);
    }

    if (key_board_state[SDL_SCANCODE_W]) {
        moveVect = moveVect + Vector2D(0, -pMoveSpeed);
    }
    if (key_board_state[SDL_SCANCODE_S]) {
        moveVect = moveVect + Vector2D(0, pMoveSpeed);
    }
    if (key_board_state[SDL_SCANCODE_A]) {
        moveVect = moveVect + Vector2D(-pMoveSpeed, 0);
    }
    if (key_board_state[SDL_SCANCODE_D]) {
        moveVect = moveVect + Vector2D(pMoveSpeed, 0);
    }

    gameState->player->deltaSpeed(moveVect);


    // shooting
    if (key_board_state[SDL_SCANCODE_UP]) {
        // TODO: There should just be a number of these loaded always, that are pulled in and out of the game
        // that way there are not slowdowns for creating and deleting many objects
        Vector2D playerSpeed = gameState->player->getSpeed();
        if (gameState->player->getLockedOn() != nullptr) {
            float playerLockOnLead = gameState->player->getLockOnLead();
            Vector2D locSpeed = gameState->player->getLockedOn()->getLocation() + ((gameState->player->getLockedOn()->getNav()->getSpeed() * gameState->deltaT) * playerLockOnLead);
            Vector2D dir = (locSpeed - gameState->player->getLocation()).normalize();
            gameState->projectiles.push_back(new Projectile(gameState->player->getLocation(), playerSpeed + dir * 1000, 16, 0.1));
        }
        else {
            Vector2D playerDir = moveVect.normalize();
            if (moveVect.magnitude() == 0) {
                gameState->projectiles.push_back(new Projectile(gameState->player->getLocation(), playerSpeed + Vector2D(1000,0), 16, 0.1));
            }
            else {
                gameState->projectiles.push_back(new Projectile(gameState->player->getLocation(), playerSpeed + playerDir * 1000, 16, 0.1));
            }
        }
    }
}


SDL_AppResult SDL_AppIterate(void* appstate)
{
    GameState* gameState = static_cast<GameState*> (appstate);


    //Calculate deltaT
    DTLAST = DTNOW;
    DTNOW = SDL_GetPerformanceCounter();
    gameState->deltaT = ((DTNOW - DTLAST) / (float)SDL_GetPerformanceFrequency());

    if (!update(gameState)) {
        return SDL_APP_SUCCESS;
    }
    switch (gameState->curState)
    {
    case StageStart:
        renderMenu(gameState);
        break;
    case StagePlay:
        renderGame(gameState);
        break;
    default:
        break;
    }

    //SDL_Delay(floor(16.666f - gameState->deltaT));
    return SDL_APP_CONTINUE;
}

bool update(GameState* gameState) {
    switch (gameState->curState)
    {
    case StageStart:
        break;
    case StagePlay:
        if (gameState->resetFlag) {
            resetGameState(gameState);
            return true;
        }

        if (gameState->gamePause) {
            // TODO: this needs to be more robust

            // cleanup
            cleaner(gameState);
            return true;
        }

        handleInput(gameState);

        // if the entity count is less than entity cap we should make some
        if ((int)gameState->entities.size() < gameState->entityCap) {
            int pick = rand() % 4;
            if (pick == 3) {
                // chose to create pirate
                Entity* newPirate = (Entity*) new EntityPirate(EntityPirate::AIBehavior::Driveby);
                int bound = AREASIZE * 2;
                newPirate->getNav()->forceLocation(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
                newPirate->getNav()->setDestination(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
                gameState->entities.push_back((Entity*)newPirate);
                std::cout << "Created a new pirate\n";
            }
            else {
                // chose to create neutral entity
                Entity* newCargo = (Entity*) new EntityCargo();
                int bound = AREASIZE * 2;
                newCargo->getNav()->forceLocation(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
                newCargo->getNav()->setDestination(Vector2D((rand() % bound) - AREASIZE, (rand() % bound) - AREASIZE));
                gameState->entities.push_back((Entity*)newCargo);
                std::cout << "Created a new entity\n";

            }
        }


        for (auto body : gameState->dynamicGravBodies) {
            body->update(gameState);
        }
        for (int i = 0; i < gameState->projectiles.size(); i++) {
            Projectile* projectile = gameState->projectiles[i];
            int r = projectile->update(gameState);
        }
        for (auto entityUncast : gameState->entities) {
            switch (entityUncast->getType())
            {
            case 'b':
            {
                entityUncast->update(gameState);
                break;
            }
            case 'c':
            {
                EntityCargo* entityCargo = (EntityCargo*)entityUncast;
                entityCargo->update(gameState);
                break;
            }
            case 'p':
            {
                EntityPirate* entityPirate = (EntityPirate*)entityUncast;
                entityPirate->update(gameState);
                break;
            }
            }
        }
        for (auto city : gameState->cities) {
            city->update(gameState);
        }
        gameState->player->update(gameState);

        // move to event handle
        if (!gameState->eventStack.empty()) {
            gameState->curState = StageEventHandle;
        }

        // cleanup
        cleaner(gameState);
        break;
    case StageEventHandle: // events that occur in play
        // TODO: make this more robust and add ui
        if (!gameState->eventStack.empty()) {
            std::string currentEvent = gameState->eventStack.back();
            std::cout << currentEvent << "\n";
            gameState->eventStack.pop_back();
        }
        else {
            gameState->curState = StagePlay;
        }
        break;
    default:
        break;
    }

    return true;
}

/* Cleans up the gamestate after each frame in play.
*  This could be deferred 
*/
void cleaner(GameState* gameState) {
    // TODO: This shit needs to be looked at for memory leaks.
    // I anticipate a lot of crashes and other issues from this code

    // Cleans dead entities
    for (int iter = 0; iter < gameState->entities.size();) {
        Entity* curEntity = gameState->entities[iter];
        if (curEntity->isToClean()) {
            if (gameState->player->getLockedOn() == curEntity) {
                gameState->player->unlockLockon();
            }



            gameState->entities.erase(gameState->entities.begin() + iter);

            delete curEntity;
            curEntity = nullptr;
        }
        else {
            iter++;
        }
    }
    // cleans projectiles
    for (int iter = 0; iter < gameState->projectiles.size();) {
        Projectile* curProjectile = gameState->projectiles[iter];
        if (curProjectile->isCull()) {
            gameState->projectiles.erase(gameState->projectiles.begin() + iter);

            delete curProjectile;
            curProjectile = nullptr;
        }
        else {
            iter++;
        }
    }
    gameState->projectiles.shrink_to_fit();
}

void renderMenu(GameState* gameState) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);

    renderText("Start", 30, 30, 32, 32);
    renderText("Press space to select", 600, 14, 16, 16);
    if (gameState->menuSelectorY == 1) {
        renderText("Seed       " + gameState->seedStringBuffer + "_", 30, 100, 20, 20);
    }
    else {
        renderText("Seed       " + gameState->seedStringBuffer, 30, 100, 20, 20);
    }
    if (gameState->debugMode) {
        renderText("Debug Mode true", 30, 140, 20, 20);
    }
    else {
        renderText("Debug Mode false", 30, 140, 20, 20);
    }

    if (gameState->menuSelectorY == 0) {
        drawCircle(renderer, 15, 46, 8);
    }
    else {
        drawCircle(renderer, 15, 110 + 40 * (gameState->menuSelectorY - 1), 8);
    }

    SDL_RenderPresent(renderer);
}

void renderEventPopup(){
    //TODO:
}

void renderGame(GameState* gameState) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);

    double pxoffset = gameState->player->getLocation().x - WINLENGTH / 2;
    double pyoffset = gameState->player->getLocation().y - WINHEIGHT / 2;

    // Draw background
    // TODO:

    // Draw Player
    drawTriangle(renderer, WINLENGTH/2, WINHEIGHT/2, 12);
    // Draw around locked on
    if (gameState->player->getLockedOn() != nullptr) {
        Entity* lockedOn = gameState->player->getLockedOn();
        float playerLockOnLead = gameState->player->getLockOnLead();
        Vector2D locSpeed = gameState->player->getLockedOn()->getLocation() + ((gameState->player->getLockedOn()->getNav()->getSpeed() * gameState->deltaT) * playerLockOnLead);
        drawSquare(renderer, lockedOn->getLocation().x - pxoffset, lockedOn->getLocation().y - pyoffset, 10);
        drawSquare(renderer, locSpeed.x - pxoffset, locSpeed.y - pyoffset, 10);
    }

    // Draw entities objects
    for (auto entity : gameState->entities) {
        double dist = (entity->getLocation() - gameState->player->getLocation()).magnitude();
        if (dist < WINLENGTH) {

            switch (entity->getFaction())
            {
            case 'e':
                SDL_SetRenderDrawColor(renderer, 0xFF, 0x0, 0x0, 0xFF);
                break;
            default:
                break;
            }

            NavigationObject* navObj = entity->getNav();
            drawTriangle(renderer, navObj->getLocation().x - pxoffset, navObj->getLocation().y - pyoffset, 12);
            SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
            if (gameState->debugMode) {
                SDL_RenderLine(renderer, navObj->getLocation().x - pxoffset, navObj->getLocation().y - pyoffset,
                    navObj->getD().x - pxoffset, navObj->getD().y - pyoffset);
                SDL_RenderLine(renderer, navObj->getLocation().x - pxoffset, navObj->getLocation().y - pyoffset,
                    navObj->getCD().x - pxoffset, navObj->getCD().y - pyoffset);
                if (navObj->closestBody != nullptr) {
                    Vector2D dVect = navObj->closestBody->location - navObj->getLocation();
                    Vector2D lineVect = navObj->getD() - navObj->getLocation();
                    Vector2D lineVecrProj;
                    lineVecrProj = dVect.proj(lineVect);
                    SDL_SetRenderDrawColor(renderer, 0, 0xFF, 0, 0);
                    SDL_RenderLine(renderer, navObj->getLocation().x - pxoffset, navObj->getLocation().y - pyoffset,
                        navObj->getLocation().x + dVect.x - pxoffset, navObj->getLocation().y + dVect.y - pyoffset);
                    SDL_SetRenderDrawColor(renderer, 0, 0, 0xFF, 0);
                    SDL_RenderLine(renderer, navObj->getLocation().x - pxoffset, navObj->getLocation().y - pyoffset,
                        navObj->getLocation().x + lineVect.x - pxoffset, navObj->getLocation().y + lineVect.y - pyoffset);
                    SDL_SetRenderDrawColor(renderer, 0xFF, 0, 0, 0);
                    SDL_RenderLine(renderer, navObj->getLocation().x - pxoffset, navObj->getLocation().y - pyoffset,
                        navObj->getLocation().x + lineVecrProj.x - pxoffset, navObj->getLocation().y + lineVecrProj.y - pyoffset);
                    SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
                }
            }
        }
    }

    // draw projectiles
    for (auto projectile : gameState->projectiles) {
        double dist = (projectile->getLocation() - gameState->player->getLocation()).magnitude();
        if (dist < WINLENGTH) { // check if the projectile can be seen by the player
            drawCircle(renderer, projectile->getLocation().x - pxoffset, projectile->getLocation().y - pyoffset, 5);
        }
    }

    // Draw Bodies
    for (auto body : gameState->staticGravBodies) {
        double dist = (body->location - gameState->player->getLocation()).magnitude() - body->radius;
        if (dist < WINLENGTH) { // check if the body can be seen by the player
            //drawCircle(renderer, body->location.x - pxoffset, body->location.y - pyoffset, body->radius);
            drawTiltedSquare(renderer, body->location.x - pxoffset, body->location.y - pyoffset, body->radius);
            drawSquare(renderer, body->location.x - pxoffset, body->location.y - pyoffset, body->radius * (2.0/3.0));
        }
    }
    for (auto body : gameState->dynamicGravBodies) {
        double dist = (body->location - gameState->player->getLocation()).magnitude() - body->radius;
        if (dist < WINLENGTH) { // check if the body can be seen by the player
            drawCircle(renderer, body->location.x - pxoffset, body->location.y - pyoffset, body->radius);
        }
    }
    for (auto city : gameState->cities) {
        Body* body = city->getTiedBody();
        double dist = (body->location - gameState->player->getLocation()).magnitude() - body->radius;
        if (dist < WINLENGTH) { // check if the body can be seen by the player
            drawCity(renderer, body->location.x - pxoffset, body->location.y - pyoffset, body->radius);
            // draw the city name
            renderText(city->getName(), body->location.x - pxoffset, -16 + body->location.y - pyoffset, 12, 14);

            //if (gameState->debugMode) {
                renderText(std::to_string(city->getID()), body->location.x - pxoffset, body->location.y - pyoffset, 12, 12);
                renderText(std::to_string(city->getpcPS()), body->location.x - pxoffset, 12 + body->location.y - pyoffset, 12, 12);
                renderText(std::to_string(city->getCurStorage()) + "|" + std::to_string(city->getStorageLimit()), 
                    body->location.x - pxoffset, 24 + body->location.y - pyoffset, 12, 12);
            //}
        }
    }

    // Draw UI
    if (gameState->debugMode) {
        renderText("Player Location" + gameState->player->getLocation().toString(), 10, 10, 12, 12);
        renderText("Player Speed   " + gameState->player->getSpeed().toString(), 10, 30, 12, 12);
        renderText("Gravity Vector " + gameState->player->getGravDelta().toString(), 10, 50, 12, 12);
        renderText("Cargo   " + std::to_string(gameState->player->getCargoCount()), 10, 70, 12, 12);
        renderText("Movement Vector" + gameState->player->getPlayerDelta().toString(), 10, 90, 12, 12);
        renderText("Thrust " + std::to_string(gameState->player->getThrust()), 10, 110, 12, 12);
        renderText("Player Health " + std::to_string(gameState->player->getHealth()), 10, 130, 12, 12);
        renderText("WinHeight " + std::to_string(WINHEIGHT), 10, 150, 12, 12);
        renderText("WinLength " + std::to_string(WINLENGTH), 10, 170, 12, 12);
        renderText("Entity Count " + std::to_string(gameState->entities.size()), 10, 190, 12, 12);
        renderText("Lockon Lead " + std::to_string(gameState->player->getLockOnLead()), 10, 210, 12, 12);
        renderText("Dt " + std::to_string(gameState->deltaT), 10, 750, 12, 12);
        if (gameState->player->isParked()) {
            renderText("parked = true", 600, 5, 12, 12);
        }
        else {
            renderText("parked = false", 600, 5, 12, 12);
        }
        if (gameState->player->isParked()) {
            renderText("moving = true", 600, 40, 12, 12);
        }
        else {
            renderText("moving = false", 600, 40, 12, 12);
        }
    }
    else {
        renderText("Location " + gameState->player->getLocation().toString(), 10, 10, 12, 12);
        renderText("Thrust   " + std::to_string(gameState->player->getThrust()), 10, 30, 12, 12);
        renderText("Health   " + std::to_string(gameState->player->getHealth()), 10, 50, 12, 12);
        renderText("Cargo   " + std::to_string(gameState->player->getCargoCount()), 10, 70, 12, 12);
    }
    

    SDL_RenderPresent(renderer);
}

void renderText(std::string text, int x, int y, int kerning, int FontSize) {
    SDL_FRect rect;
    SDL_FRect selectRect;
    rect.x = x; rect.y = y;
    rect.h = FontSize; rect.w = FontSize;
    selectRect.h = 32; selectRect.w = 32;

    for (char c : text) {
        int choice = c - 32;
        if (c == '\n') {
            rect.y += FontSize;
            rect.x = x;
        }
        if (choice < 0 || choice > 127 - 32) {
            continue;
        }
        int getx = choice % 11;
        int gety = choice / 11;

        selectRect.x = getx * 32; selectRect.y = gety * 32;

        SDL_RenderTexture(renderer, letterTexture, &selectRect, &rect);
        rect.x += kerning;
    }
}