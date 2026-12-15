/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:20 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:37:15 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

int	is_stopped(t_sim *s)
{
	int	stop;

	pthread_mutex_lock(&s->print_lock);
	stop = s->stop;
	pthread_mutex_unlock(&s->print_lock);
	return (stop);
}

/* Sleeps in small steps so it stays precise and stops quickly
   (even smaller steps during the last millisecond). */
void	sleep_ms(t_sim *s, long ms)
{
	long	end;

	end = now_ms() + ms;
	while (now_ms() < end && !is_stopped(s))
	{
		if (end - now_ms() > 1)
			usleep(500);
		else
			usleep(100);
	}
}

/* Called with sim->lock held: lets it go, sleeps, takes it back.
   Sleeps until my dongles end their cooldown (exactly on time, so no
   delay builds up), but never more than 0.5 ms. */
void	wait_a_bit(t_coder *c)
{
	struct timeval	tv;
	long			wait;

	wait = c->first->free_at;
	if (c->second->free_at > wait)
		wait = c->second->free_at;
	gettimeofday(&tv, NULL);
	wait = wait * 1000 - (tv.tv_sec * 1000000 + tv.tv_usec);
	if (wait <= 0 || wait > 500)
		wait = 500;
	pthread_mutex_unlock(&c->sim->lock);
	usleep(wait);
	pthread_mutex_lock(&c->sim->lock);
}

/* Prints "has taken a dongle" `dongles` times, then msg (if not NULL),
   as one block: no other line can come in between.
   Prints nothing once the simulation has stopped. */
void	print_state(t_coder *c, char *msg, int dongles)
{
	long	time;

	pthread_mutex_lock(&c->sim->print_lock);
	time = now_ms() - c->sim->start;
	while (!c->sim->stop && dongles > 0)
	{
		printf("%ld %d has taken a dongle\n", time, c->id);
		dongles--;
	}
	if (!c->sim->stop && msg)
		printf("%ld %d %s\n", time, c->id, msg);
	pthread_mutex_unlock(&c->sim->print_lock);
}
