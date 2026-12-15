/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:23:59 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:37:29 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* fifo: deadline is 0 for everyone, so only the ticket counts.
   edf: deadline = last compile start + time_to_burnout. */
static t_request	new_request(t_coder *c)
{
	t_request	req;

	req.id = c->id;
	req.ticket = c->sim->tickets++;
	req.deadline = 0;
	if (c->sim->edf)
		req.deadline = c->last_compile + c->sim->t_burnout;
	return (req);
}

/* Free = nobody holds it and its cooldown is over. */
static int	is_free(t_dongle *d, long now)
{
	return (!d->taken && now >= d->free_at);
}

/* The coder at the top of d's queue goes first, but it only blocks me
   if it can take both of its dongles right now. */
static int	blocked_on(t_coder *c, t_dongle *d, long now)
{
	t_coder	*top;

	if (d->queue[0].id == c->id)
		return (0);
	top = &c->sim->coders[d->queue[0].id - 1];
	return (is_free(top->first, now) && is_free(top->second, now));
}

static int	can_take(t_coder *c)
{
	long	now;

	now = now_ms();
	if (!is_free(c->first, now) || !is_free(c->second, now))
		return (0);
	return (!blocked_on(c, c->first, now) && !blocked_on(c, c->second, now));
}

/* Puts one request in both dongle queues, waits, then takes BOTH dongles
   at once. Returns 1 when they are ours, 0 if the simulation stopped. */
int	take_dongles(t_coder *c)
{
	t_request	req;
	int			got;

	pthread_mutex_lock(&c->sim->lock);
	req = new_request(c);
	heap_push(c->first, req);
	heap_push(c->second, req);
	got = 0;
	while (!got && !is_stopped(c->sim))
	{
		got = can_take(c);
		if (!got)
			wait_a_bit(c);
	}
	if (got)
	{
		heap_remove(c->first, c->id);
		heap_remove(c->second, c->id);
		c->first->taken = 1;
		c->second->taken = 1;
		c->last_compile = now_ms();
	}
	pthread_mutex_unlock(&c->sim->lock);
	return (got);
}
