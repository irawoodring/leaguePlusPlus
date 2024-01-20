#include "player.h"
#include "LEAGUE/engine.h"

#include <iostream>

Player::Player(){
	loadImage("/Users/woodriir/Repos/LEAGUE/assets/cat.png");
}

Player::~Player(){

}

void Player::update(double delta){
	auto events = Engine::getEvents();
	for(auto& event : events){
		if(event.type == SDL_KEYDOWN){
			switch(event.key.keysym.sym){
				case SDLK_w:
					y = y - 250 * delta;
					break;
				case SDLK_s:
					y = y + 250 * delta;
					break;
				case SDLK_a:
					x = x - 250 * delta;
					break;
				case SDLK_d:
					x = x + 250 * delta;
			}
		}
	}
}

void Player::draw(SDL_Renderer* renderer){
	SDL_Rect dest;
	dest.x = x;
	dest.y = y;
	dest.w = rect.w;
	dest.h = rect.h;
	int result = SDL_RenderCopy(renderer, texture, NULL, &dest);
	if(result != 0){
		std::cout << SDL_GetError() << std::endl;
	}
}
