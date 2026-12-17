/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:03 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/17 15:27:09 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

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

void	heap_remove(t_dongle *d, int id)
{
	if (d->queue[0].id == id)
		heap_pop(d);
	else
		d->size--;
}
