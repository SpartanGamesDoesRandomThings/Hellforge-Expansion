-- HD2-Addon: mods/hfe/field_editor_binding
-- Optional bridge to CowboyBingus Mod Bindings Menu API 1 with extended bindings.
local id = "hfe.field_console.open"
local ok, ffi = pcall(require, "ffi")
if not ok then return end
pcall(ffi.cdef, [[void *OpenFileMappingA(unsigned long,int,const char *);]])
pcall(ffi.cdef, [[unsigned long GetCurrentProcessId(void);]])
pcall(ffi.cdef, [[void *MapViewOfFile(void *,unsigned long,unsigned long,unsigned long,size_t);]])
pcall(ffi.cdef, [[int CloseHandle(void *);]])
local name = "Local\\HFE.FieldEditor.Binding.v1." .. tonumber(ffi.C.GetCurrentProcessId())
local shared,seen,registered,held,lastRequest,retry=nil,nil,false,true,0,0
local buttons={[1]={'mouse','left'},[2]={'mouse','right'},[4]={'mouse','middle'},[5]={'mouse','extra_1'},[6]={'mouse','extra_2'}}
local keys={[8]='backspace',[9]='tab',[13]='enter',[32]='space',[33]='page up',[34]='page down',[35]='end',[36]='home',[37]='left',[38]='up',[39]='right',[40]='down',[45]='insert',[46]='delete',[186]=';',[187]='=',[188]=',',[189]='-',[190]='.',[191]='/',[192]='`',[219]='[',[220]='\\',[221]=']',[222]="'"}
local pad={'d_up','d_down','d_left','d_right','start','back','left_thumb','right_thumb','left_shoulder','right_shoulder','a','b','x','y','left_trigger','right_trigger'}
local function spec(k)
    if k>=256 and k<272 then return {button=pad[k-255],device='controller'} end
    if buttons[k] then return {button=buttons[k][2],device='mouse'} end
    if k>=112 and k<=135 then return 'f'..(k-111) end
    if (k>=65 and k<=90) or (k>=48 and k<=57) then return string.lower(string.char(k)) end
    return keys[k]
end
local function step(dt)
    if not shared then
        retry=retry-(tonumber(dt) or 0.016)
        if retry>0 then return end
        retry=1
        local h=ffi.C.OpenFileMappingA(6,0,name)
        if h==nil then return end
        local p=ffi.C.MapViewOfFile(h,6,0,0,32);ffi.C.CloseHandle(h)
        if p==nil then return end
        shared=ffi.cast("volatile int32_t*",p)
    end
    local menu=rawget(_G,'ModBindingsMenu')
    if not menu or not menu.extended then shared[0]=0;return end
    if menu~=seen then
        seen=menu
        registered=menu.register_binding(id,'Open Expansion editor',nil,{category='HellForge Expansion',backend='extended',default='f7'})
    end
    if not registered then shared[0]=0;return end
    local down=menu.is_down(id)
    shared[0]=down~=nil and 1 or 0
    local seq=tonumber(shared[2])
    if seq~=lastRequest then
        lastRequest=seq
        local button=spec(tonumber(shared[3]))
        local accepted=button and menu.set_binding(id,{button})
        shared[5]=accepted and 1 or -1
        shared[4]=seq
        held=true
    elseif down and not held then shared[1]=shared[1]+1 end
    held=down~=false
end
local previous=rawget(_G,'update')
local healthy=true
update=function(dt,...)
    if healthy then healthy=pcall(step,dt);if not healthy and shared then shared[0]=0 end end
    if type(previous)=='function' then return previous(dt,...) end
end
