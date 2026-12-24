from bisect import bisect_right


def _free(base, taken):
    name = base
    number = 1
    while name in taken:
        number += 1
        name = f"{base}_{number}"
    taken.add(name)
    return name


def _children(labels, sites):
    ordered = sorted(labels)
    found = {}
    for at, target in sorted(set(sites)):
        place = bisect_right(ordered, at) - 1
        if place >= 0 and ordered[place] >> 16 == at >> 16:
            found.setdefault(ordered[place], []).append(target)
    return found


def plan_data_names(labels, known, readers, jumpers, sites, taken=()):
    taken = set(taken) | set(known.values())
    names = {}
    for addr in sorted(labels):
        if addr in known:
            continue
        for users, word in ((jumpers, "jumps"), (readers, "data")):
            owner = next((name for name in users.get(addr, ()) if name), None)
            if owner:
                names[addr] = _free(f"{owner}_{word}", taken)
                break
    children = _children(labels, sites)
    work = [a for a in sorted(labels) if a in known or a in names]
    while work:
        following = []
        for parent in work:
            base = known.get(parent) or names[parent]
            for number, child in enumerate(children.get(parent, ())):
                if child in labels and child not in known and child not in names:
                    names[child] = _free(f"{base}_{number:02X}", taken)
                    following.append(child)
        work = following
    return names
