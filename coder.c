/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:23:48 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:37:32 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* With 1 coder there is only 1 dongle: take it and wait to burn out. */
static void	*lonely_coder(t_coder *c)
{
	print_state(c, NULL, 1);
	while (!is_stopped(c->sim))
		usleep(500);
	return (NULL);
}

/* Puts both dongles back, starts their cooldown. */
static void	release_dongles(t_coder *c)
{
	pthread_mutex_lock(&c->sim->lock);
	c->compiles++;
	c->first->taken = 0;
	c->second->taken = 0;
	c->first->free_at = now_ms() + c->sim->cooldown;
	c->second->free_at = c->first->free_at;
	pthread_mutex_unlock(&c->sim->lock);
}

/* All coders wait for the same start time, so they begin together. */
void	*coder_routine(void *arg)
{
	t_coder	*c;

	c = (t_coder *)arg;
	while (now_ms() < c->sim->start)
		usleep(100);
	if (c->first == c->second)
		return (lonely_coder(c));
	while (take_dongles(c))
	{
		print_state(c, "is compiling", 2);
		sleep_ms(c->sim, c->sim->t_compile);
		release_dongles(c);
		print_state(c, "is debugging", 0);
		sleep_ms(c->sim, c->sim->t_debug);
		print_state(c, "is refactoring", 0);
		sleep_ms(c->sim, c->sim->t_refactor);
	}
	return (NULL);
}
