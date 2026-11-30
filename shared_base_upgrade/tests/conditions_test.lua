local rules = assert(loadfile(arg[1]))()
local bases = {
    {id="a", guild_id="g1", active=true},
    {id="b", guild_id="g1", active=true},
    {id="rival", guild_id="g2", active=true},
    {id="closed", guild_id="g1", active=false},
}
local function building(id, base, kind, guild, completed, exists)
    return {id=id, base_id=base, kind=kind, guild_id=guild or "g1",
        completed=completed ~= false, exists=exists ~= false}
end
local buildings = {
    building("a1", "a", "A"), building("a2", "a", "B"),
    building("b1", "b", "C"), building("foreign", "rival", "D", "g2"),
    building("closed", "closed", "D"), building("unfinished", "b", "D", "g1", false),
    building("destroyed", "b", "D", "g1", true, false), building("b1", "b", "C"),
    building("foreign-in-base", "a", "D", "g2"), building("outside", "outside", "D"),
}
local function build(required, ...)
    return {type="build", required=required, kinds={...}}
end
local tasks = {build(1, "A"), build(1, "B"), build(1, "C")}
assert(rules.check("g1", "a", bases, buildings, tasks).all_complete)
assert(rules.check("g1", "b", bases, buildings, tasks).all_complete)
assert(rules.check("g2", "a", bases, buildings, tasks) == nil)
assert(rules.check("g1", "a", bases, buildings, {build(1, "D")}).missions[1].current == 0)
assert(rules.check("g1", "a", bases, buildings, {build(2, "C", "C")}).missions[1].current == 1)
assert(rules.check("g1", "a", bases, buildings, {build(2, "A", "C")}).all_complete)
assert(not rules.check("g1", "a", bases, buildings, {build(1, "A"), {type="worker", native_complete=false}}).all_complete)
assert(rules.check("g1", "a", bases, buildings, {build(1, "A"), {type="worker"}}) == nil)
assert(rules.check("g1", "a", bases, buildings, {build(0, "A")}) == nil)
buildings[3].exists = false
buildings[8].exists = false
assert(not rules.check("g1", "a", bases, buildings, tasks).all_complete)
buildings[1].base_id = "b"
buildings[#buildings+1] = building("a1", "a", "A")
assert(rules.check("g1", "a", bases, buildings, tasks) == nil)
print("11 shared base condition scenarios passed")

