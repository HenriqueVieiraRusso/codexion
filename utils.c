/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:20 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/17 15:28:29 by hevieira         ###   ########.fr       */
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
