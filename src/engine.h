#ifndef		__H__ENGINE__
#define		__H__ENGINE__

#include <glad.h>
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> // for glm::perspective, glm::lookAt
#include <glm/gtc/type_ptr.hpp>   
#include <vector>
#include <string>

#include "game_objects.h"


class Engine {
	public:
		static Engine& instance() {
			static Engine instance;
			return instance;
		}

		// Delete copy & move
		Engine(const Engine&) = delete;
		Engine& operator=(const Engine&) = delete;
		Engine(Engine&&) = delete;
		Engine& operator=(Engine&&) = delete;

		bool init();
		void shutdown();
		void run();
		GameObject loadOBJ(const std::string& path);
		void add_updateable(GameObject obj);
		void add_drawable(GameObject obj);
		GLuint get_shader_program();

	private:
		Engine();
		~Engine() = default;
		bool init_shaders();
		bool setupMesh(GameObject& obj);
		void processInput();
		void update(float deltaTime);
		void render(GameObject& obj);
		GLuint shaderProgram, VAO, VBO, EBO;
		SDL_Renderer* renderer = nullptr;
		SDL_Window* window = nullptr;
		bool running;
		glm::vec3 cameraPos    = glm::vec3(0.0f, 0.0f, 20.0f);  // Camera is 3 units back along Z
		glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
		glm::vec3 cameraUp     = glm::vec3(0.0f, 1.0f, 0.0f);  // Up is +Y
		std::vector<GameObject> updateables;
		std::vector<GameObject> drawables;
};


#endif
