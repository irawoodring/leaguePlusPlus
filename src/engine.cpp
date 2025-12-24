#include <iostream>

#include <glad.h>   // Load before SDL3
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include "constants.h"
#include "engine.h"
#include <tiny_obj_loader.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> // for glm::perspective, glm::lookAt
#include <glm/gtc/type_ptr.hpp>         // for glm::value_ptr


Engine::Engine(){

}

bool Engine::init() {
	if(!SDL_Init(SDL_INIT_VIDEO)){
		std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
		return false;
	}

	// Set OpenGL attributes (here using OpenGL 3.3 Core)
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

	window = SDL_CreateWindow(
			Constants::GAME_NAME,
			Constants::WINDOW_WIDTH,
			Constants::WINDOW_HEIGHT,
			SDL_WINDOW_OPENGL //| SDL_WINDOW_RESIZABLE
			);

	if (!window) {
		std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
		return false;
	}

	// SDL3: no renderer flags
	//renderer = SDL_CreateRenderer(window, nullptr);

	//if (!renderer) {
	//    std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
	//    return false;
	//}

	// Create OpenGL context
	SDL_GLContext gl_context = SDL_GL_CreateContext(window);
	if (!gl_context) {
		printf("SDL_GL_CreateContext Error: %s\n", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}
	if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
		std::cerr << "Failed to initialize GLAD" << std::endl;
		return false;
	}

	glViewport(0, 0, Constants::WINDOW_WIDTH, Constants::WINDOW_HEIGHT);
	glEnable(GL_DEPTH_TEST);

	// Enable VSync
	SDL_GL_SetSwapInterval(1);

	init_shaders();
	running = true;
	return true;
}

bool Engine::init_shaders(){
	// Simple vertex and fragment shaders
	const char *vertexShaderSource =
		"#version 330 core\n"

		// Vertex attributes
		"layout(location = 0) in vec3 aPos;\n"
		"layout(location = 1) in vec3 aNormal;\n"
		"layout(location = 2) in vec2 aUV;\n"

		// Uniforms for transformation
		"uniform mat4 uModel;\n"
		"uniform mat4 uView;\n"
		"uniform mat4 uProjection;\n"
		"uniform vec4 uColor;\n"

		// Outputs to fragment shader (optional)
		"out vec3 FragNormal;\n"
		"out vec2 FragUV;\n"
		"out vec4 FragColor;\n"

		"void main()\n"
		"{\n"
		// Transform position to clip space
		"    gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);\n"

		// Pass normal and UV to fragment shader
		"    FragNormal = aNormal;\n"
		"    FragUV = aUV;\n"
		"	 FragColor = uColor;"
		"}";

	const char *fragmentShaderSource =
		"#version 330 core\n"
		"uniform vec4 uColor;\n"
		"out vec4 FragColor;\n"
		"void main() {\n"
		"   FragColor = uColor;\n"
		"}\n";

	// Compile vertex shader
	GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
	glCompileShader(vertexShader);

	// Compile fragment shader
	GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
	glCompileShader(fragmentShader);

	// Link shaders into a program
	shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);

	//glDeleteShader(vertexShader);
	//glDeleteShader(fragmentShader);

	return true;
}

void Engine::shutdown() {
	glDeleteProgram(shaderProgram);
	//SDL_GL_DeleteContext(gl_context);
	//SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
}

void Engine::run() {
	Uint64 lastCounter = SDL_GetPerformanceCounter();
	Uint64 frequency = SDL_GetPerformanceFrequency();
	SDL_Event event;
	while (running) {
		Uint64 currentCounter = SDL_GetPerformanceCounter();
		float deltaTime =
			static_cast<float>(currentCounter - lastCounter) / frequency;
		lastCounter = currentCounter;

		processInput();
		update(deltaTime);
		glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		
		for (auto obj : gameObjects) {
			//if (auto u = obj->get<IUpdateable>())
			//	u->update(dt);

			//if (auto d = obj->get<IDrawable>())
			//	d->draw();

			render(obj);
		}


		SDL_GL_SwapWindow(window);
	}
}

void Engine::update(float deltaTime){

}

void Engine::render(GameObject* obj){
	glUseProgram(shaderProgram);
	// Assume shaderProgram is your linked shader program
	GLint colorLoc = glGetUniformLocation(shaderProgram, "uColor");
	if (colorLoc == -1) {
    	std::cerr << "Could not find uniform 'uColor'" << std::endl;
	}

	glUniform4f(colorLoc, obj->get<DrawComponent>()->mesh.color.r, obj->get<DrawComponent>()->mesh.color.g, obj->get<DrawComponent>()->mesh.color.b, 1.0f);	
	//glm::mat4 model = glm::mat4(1.0f);
	//model = glm::translate(model, meshPos);
	glm::mat4 model = obj->get<DrawComponent>()->transform;
	glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, cameraUp);
	glm::mat4 projection = glm::perspective(glm::radians(60.0f),
			Constants::WINDOW_WIDTH / float(Constants::WINDOW_HEIGHT),
			0.1f, 100.0f);

	glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
	glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uView"), 1, GL_FALSE, glm::value_ptr(view));
	glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uProjection"), 1, GL_FALSE, glm::value_ptr(projection));

	glBindVertexArray(obj->get<DrawComponent>()->mesh.VAO);
	glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(obj->get<DrawComponent>()->mesh.indices.size()), GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}

void Engine::processInput() {
	SDL_Event event;

	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_EVENT_QUIT) {
			running = false;
		}

		if (event.type == SDL_EVENT_KEY_DOWN) {
			// Get the vectors corresponding to the camera's current front and right
			glm::vec3 cameraFront = glm::normalize(cameraTarget - cameraPos);
			glm::vec3 cameraRight = glm::normalize(glm::cross(cameraFront, cameraUp));
			// Calculate vector between camera and target
			glm::vec3 offset = cameraPos - cameraTarget;

			if (event.key.key == SDLK_ESCAPE) {
				running = false;
			} 
			else if (event.key.key == SDLK_A){ // move left
				cameraPos -= cameraRight * 0.1f; // smaller step
				cameraTarget -= cameraRight * 0.1f;
			} 
			else if (event.key.key == SDLK_D){ // move right
				cameraPos += cameraRight * 0.1f;
				cameraTarget += cameraRight * 0.1f;
			}
			else if (event.key.key == SDLK_W){ // move forward
				cameraPos += cameraFront * 0.1f;
				cameraTarget += cameraFront * 0.1f;
			}
			else if (event.key.key == SDLK_S){ // move backward
				cameraPos -= cameraFront * 0.1f;
				cameraTarget -= cameraFront * 0.1f;
			}
			else if(event.key.key == SDLK_Q){
				float angle = glm::radians(-5.0f);
				glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0));
				glm::vec4 rotatedOffset = rotation * glm::vec4(offset, 1.0f);
				cameraPos = cameraTarget + glm::vec3(rotatedOffset);
			}
			else if(event.key.key == SDLK_E){
				float angle = glm::radians(5.0f);
				glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0));
				glm::vec4 rotatedOffset = rotation * glm::vec4(offset, 1.0f);
				cameraPos = cameraTarget + glm::vec3(rotatedOffset);
			}
		}
	}
}

GameObject* Engine::loadOBJ(const std::string& path) { 
	GameObject* tmp = new GameObject();
	tmp->add(std::make_unique<DrawComponent>());
	tinyobj::attrib_t attrib; 
	std::vector<tinyobj::shape_t> shapes; 
	std::vector<tinyobj::material_t> materials; 
	std::string warn, err; 
	bool ok = tinyobj::LoadObj( &attrib, &shapes, &materials, &warn, &err, path.c_str() );
	if (!warn.empty()) std::cout << warn << '\n';
	if (!err.empty()) std::cerr << err << '\n';
	if (!ok) return tmp; 
	for (const auto& shape : shapes) { 
		for (const auto& idx : shape.mesh.indices) { 
			Vertex v{}; 
			v.position = { attrib.vertices[3 * idx.vertex_index + 0], attrib.vertices[3 * idx.vertex_index + 1], attrib.vertices[3 * idx.vertex_index + 2] };
			if (idx.normal_index >= 0) { 
				v.normal = { attrib.normals[3 * idx.normal_index + 0], attrib.normals[3 * idx.normal_index + 1], attrib.normals[3 * idx.normal_index + 2] }; 
			} 
			if (idx.texcoord_index >= 0) { v.texcoord = { attrib.texcoords[2 * idx.texcoord_index + 0], attrib.texcoords[2 * idx.texcoord_index + 1] };
			} 
			tmp->get<DrawComponent>()->mesh.indices.push_back( static_cast<uint32_t>(tmp->get<DrawComponent>()->mesh.vertices.size()) ); 
			tmp->get<DrawComponent>()->mesh.vertices.push_back(v); 
		} 
	} 
	setupMesh(tmp); 
	return tmp; 
}

void Engine::add_game_object(GameObject* obj){
	gameObjects.push_back(obj);
}

bool Engine::setupMesh(GameObject* obj) {
	glGenVertexArrays(1, &(obj->get<DrawComponent>()->mesh.VAO));
	glGenBuffers(1, &(obj->get<DrawComponent>()->mesh.VBO));
	glGenBuffers(1, &(obj->get<DrawComponent>()->mesh.EBO));

	glBindVertexArray(obj->get<DrawComponent>()->mesh.VAO);

	glBindBuffer(GL_ARRAY_BUFFER, obj->get<DrawComponent>()->mesh.VBO);
	glBufferData(GL_ARRAY_BUFFER,
			obj->get<DrawComponent>()->mesh.vertices.size() * sizeof(Vertex),
			obj->get<DrawComponent>()->mesh.vertices.data(),
			GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, obj->get<DrawComponent>()->mesh.EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,
			obj->get<DrawComponent>()->mesh.indices.size() * sizeof(uint32_t),
			obj->get<DrawComponent>()->mesh.indices.data(),
			GL_STATIC_DRAW);

	// position
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
			sizeof(Vertex),
			(void*)offsetof(Vertex, position));
	glEnableVertexAttribArray(0);

	// normal
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
			sizeof(Vertex),
			(void*)offsetof(Vertex, normal));
	glEnableVertexAttribArray(1);

	// texcoord
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
			sizeof(Vertex),
			(void*)offsetof(Vertex, texcoord));
	glEnableVertexAttribArray(2);

	glBindVertexArray(0);
	return true;
}
