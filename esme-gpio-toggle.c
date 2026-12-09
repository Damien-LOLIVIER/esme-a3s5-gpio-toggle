/*
 * esme-gpio-toggle : inverse l'etat d'une GPIO toutes les secondes.
 * Usage : esme-gpio-toggle [--gpio <GPIO_ID>]   (GPIO 26 par defaut)
 * API libgpiod v1 (>= 1.6, < 2.0)
 */
#include <gpiod.h>
#include <getopt.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define GPIO_CHIP     "/dev/gpiochip0"
#define DEFAULT_GPIO  26
#define CONSUMER      "esme-gpio-toggle"

static volatile sig_atomic_t running = 1;

static void on_signal(int sig)
{
	(void)sig;
	running = 0;
}

static void usage(const char *prog)
{
	fprintf(stderr, "Usage: %s [--gpio <GPIO_ID>]\n", prog);
}

int main(int argc, char **argv)
{
	unsigned int gpio = DEFAULT_GPIO;
	struct gpiod_chip *chip;
	struct gpiod_line *line;
	int value = 0;
	int ret = EXIT_SUCCESS;
	int c;

	static const struct option long_opts[] = {
		{ "gpio", required_argument, NULL, 'g' },
		{ "help", no_argument,       NULL, 'h' },
		{ NULL, 0, NULL, 0 }
	};

	/* Lecture des arguments de la ligne de commande */
	while ((c = getopt_long(argc, argv, "g:h", long_opts, NULL)) != -1) {
		switch (c) {
		case 'g': {
			char *end;
			long v = strtol(optarg, &end, 10);
			if (*end != '\0' || v < 0) {
				fprintf(stderr, "GPIO invalide : %s\n", optarg);
				return EXIT_FAILURE;
			}
			gpio = (unsigned int)v;
			break;
		}
		case 'h':
			usage(argv[0]);
			return EXIT_SUCCESS;
		default:
			usage(argv[0]);
			return EXIT_FAILURE;
		}
	}

	/* Arret propre sur Ctrl+C ou kill (utile pour start-stop-daemon) */
	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	/* Ouverture du controleur GPIO */
	chip = gpiod_chip_open(GPIO_CHIP);
	if (!chip) {
		perror("gpiod_chip_open");
		return EXIT_FAILURE;
	}

	/* Recuperation de la ligne correspondant a la GPIO */
	line = gpiod_chip_get_line(chip, gpio);
	if (!line) {
		perror("gpiod_chip_get_line");
		gpiod_chip_close(chip);
		return EXIT_FAILURE;
	}

	/* Configuration de la ligne en sortie */
	if (gpiod_line_request_output(line, CONSUMER, value) < 0) {
		perror("gpiod_line_request_output");
		gpiod_chip_close(chip);
		return EXIT_FAILURE;
	}

	printf("Toggle de la GPIO %u toutes les secondes (Ctrl+C pour arreter)\n", gpio);

	/* Boucle infinie : inversion de la valeur toutes les secondes */
	while (running) {
		value = !value;
		if (gpiod_line_set_value(line, value) < 0) {
			perror("gpiod_line_set_value");
			ret = EXIT_FAILURE;
			break;
		}
		sleep(1);
	}

	/* Liberation des ressources */
	gpiod_line_release(line);
	gpiod_chip_close(chip);
	return ret;
}
