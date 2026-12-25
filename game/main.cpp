#include "../engine/Application.h"

int main() {
	Application application;
	application.init();
	application.run();
	application.clean();
}