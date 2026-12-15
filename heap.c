/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:03 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:37:27 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Returns 1 if request a must be served before request b.
   1) smaller deadline first (edf only, it is always 0 with fifo)
   2) then smaller ticket first = the request that arrived first
   LIFO recode: change "a.ticket < b.ticket" to "a.ticket > b.ticket". */
int	has_priority(t_request a, t_request b)
{
	if (a.deadline != b.deadline)
		return (a.deadline < b.deadline);
	return (a.ticket < b.ticket);
}

static void	swap_request(t_request *a, t_request *b)
{
	t_request	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

/* Adds req at the end, then moves it up while it beats its parent. */
void	heap_push(t_dongle *d, t_request req)
{
	int	i;

	i = d->size;
	d->queue[i] = req;
	d->size++;
	while (i > 0 && has_priority(d->queue[i], d->queue[(i - 1) / 2]))
	{
		swap_request(&d->queue[i], &d->queue[(i - 1) / 2]);
		i = (i - 1) / 2;
	}
}

/* Removes the top, puts the last one on top, moves it down. */
void	heap_pop(t_dongle *d)
{
	int	i;
	int	child;

	d->size--;
	d->queue[0] = d->queue[d->size];
	i = 0;
	while (2 * i + 1 < d->size)
	{
		child = 2 * i + 1;
		if (child + 1 < d->size
			&& has_priority(d->queue[child + 1], d->queue[child]))
			child++;
		if (!has_priority(d->queue[child], d->queue[i]))
			break ;
		swap_request(&d->queue[i], &d->queue[child]);
		i = child;
	}
}

/* Removes the request of coder id. The queue holds at most 2 requests,
   so if it is not the top, it is the last one: just drop it. */
void	heap_remove(t_dongle *d, int id)
{
	if (d->queue[0].id == id)
		heap_pop(d);
	else
		d->size--;
}
