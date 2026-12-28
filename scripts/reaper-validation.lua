-- SPDX-License-Identifier: AGPL-3.0-only
-- Run only in the dedicated test profile with a fresh project.
local r = reaper
local dir = r.GetResourcePath()
if not dir:match('/build/validation/reaper$') or r.CountTracks(0)~=0 then return end
local project,file=r.EnumProjects(-1,'')
if file~='' or r.IsProjectDirty(project)~=0 or r.GetPlayState()~=0 then return end
local f = assert(io.open(dir..'/session.log','w'))
local function log(...)
    for _,v in ipairs({...}) do f:write(tostring(v),' ') end
    f:write('\n')
    f:flush()
end
local function track(name)
    local i=r.CountTracks(0)
    r.InsertTrackAtIndex(i,true)
    local t=r.GetTrack(0,i)
    r.GetSetMediaTrackInfo_String(t,'P_NAME',name,true)
    return t
end
local function media(t,name,pos)
    local src=assert(r.PCM_Source_CreateFromFile(dir..'/../../ducking/'..name..'.wav'))
    local item=r.AddMediaItemToTrack(t)
    r.SetMediaItemPosition(item,pos,false)
    r.SetMediaItemLength(item,8,false)
    for _,field in ipairs({'D_FADEINLEN','D_FADEOUTLEN'}) do r.SetMediaItemInfo_Value(item,field,0) end
    r.SetMediaItemTake_Source(r.AddTakeToMediaItem(item),src)
end
local function param(t,fx,name)
    for i=0,r.TrackFX_GetNumParams(t,fx)-1 do
        local _,label=r.TrackFX_GetParamName(t,fx,i,'')
        if label==name then return i end
    end
    error(name)
end
local expected={}
local function main()
    log(r.GetAppVersion())
    for k,v in pairs({PROJECT_SRATE_USE=1,PROJECT_SRATE=48000,RENDER_SRATE=48000,
        RENDER_SETTINGS=0,RENDER_CHANNELS=2,RENDER_BOUNDSFLAG=0,RENDER_STARTPOS=0,
        RENDER_ENDPOS=120,RENDER_TAILFLAG=0}) do r.GetSetProjectInfo(0,k,v,true) end
    r.GetSetProjectInfo_String(0,'RENDER_FILE',dir,true)
    r.GetSetProjectInfo_String(0,'RENDER_PATTERN','Convect-render',true)
    r.GetSetProjectInfo_String(0,'RENDER_FORMAT','ZXZhdxgAAQ==',true)
    local key=track('Kick - sidechain only')
    r.SetMediaTrackInfo_Value(key,'B_MAINSEND',0)
    for j,fmt in ipairs({'AU','VST3','CLAP'}) do
        for n,scenario in ipairs({'Bypass','Dry','Chorus','Ducking','Automation'}) do
            local pos=(j-1)*40+(n-1)*8
            local label=fmt..' - '..scenario
            local t=track(label)
            r.SetMediaTrackInfo_Value(t,'I_NCHAN',4)
            media(t,'pad',pos)
            local fx=r.TrackFX_AddByName(t,fmt..': Convect (Confine Project)',false,-1)
            assert(fx>=0,label)
            local function set(name,v)
                local i=param(t,fx,name)
                assert(r.TrackFX_SetParamNormalized(t,fx,i,v))
                expected[#expected+1]={t,fx,i,v,label,name}
            end
            if n~=5 then set('Hold',1) set('Depth',0) end
            if n==1 then set('Bypass',1)
            elseif n==2 then set('Mix',0)
            elseif n==4 then
                set('Duck Source',1)
                set('Duck Effect',.85)
                set('Duck Dry',.20)
                media(key,'kick',pos)
                local send=r.CreateTrackSend(key,t)
                assert(r.SetTrackSendInfo_Value(key,0,send,'I_DSTCHAN',2))
                for pin=2,3 do r.TrackFX_SetPinMappings(t,fx,0,pin,1<<pin,0) end
            elseif n==5 then
                set('Hold',0)
                set('Depth',.7)
                set('Feedback',.6)
                local env=assert(r.GetFXEnvelope(t,fx,param(t,fx,'Mode'),true))
                for k,v in ipairs({0,.5,1,0}) do
                    assert(r.InsertEnvelopePoint(env,pos+(k-1)*2,fmt=='AU' and v*2 or v,1,0,false,true))
                end
                r.Envelope_SortPoints(env)
            end
            r.AddProjectMarker2(0,false,pos,0,label,-1,0)
            local _,pdc=r.TrackFX_GetNamedConfigParm(t,fx,'pdc')
            local _,rate=r.TrackFX_GetFormattedParamValue(t,fx,param(t,fx,'Rate'),'')
            log(label,'pdc',pdc,'rate',rate)
        end
    end
    for _,name in ipairs({'Confine','Contort'}) do
        local t=track(name..' - coexistence')
        r.SetMediaTrackInfo_Value(t,'B_MAINSEND',0)
        assert(r.TrackFX_AddByName(t,'VST3: '..name..' (Confine Project)',false,-1)>=0)
    end
    r.UpdateArrange()
end
local function finish()
    assert(r.TrackFX_GetEnabled(r.GetTrack(0,11),0),'CLAP FX must stay enabled')
    for _,e in ipairs(expected) do
        local v=r.TrackFX_GetParamNormalized(e[1],e[2],e[3])
        if math.abs(v-e[4])>.001 then log('MISMATCH',e[5],e[6],v,e[4]) end
    end
    r.SetEditCurPos(0,true,false)
    r.Main_SaveProjectEx(0,dir..'/Convect.RPP',0)
    log('saved',r.CountTracks(0))
end
local ok,err=pcall(main)
if not ok then log('ERROR',err) f:close() return end
-- CLAP parameter edits are delivered when the first processing block runs.
local master=r.GetMasterTrack(0)
local old=r.GetMediaTrackInfo_Value(master,'D_VOL')
r.SetMediaTrackInfo_Value(master,'D_VOL',0)
local function active()
    if r.EnumProjects(-1,'')==project then return true end
    if r.ValidatePtr(project,'ReaProject*') then
        r.OnStopButtonEx(project)
        r.SetMediaTrackInfo_Value(master,'D_VOL',old)
    end
    log('ERROR','project changed')
    f:close()
    return false
end
local j=0
local function play()
    if not active() then return end
    j=j+1
    local pos=24+40*(j-1)
    local tr=r.GetTrack(0,5*(j-1)+4)
    r.SetEditCurPos(pos,true,false)
    r.OnPlayButton()
    local start=r.time_precise()
    local restarted=false
    local step=0
    local automation=r.GetTrack(0,5*j)
    r.TrackFX_Show(automation,0,3)
    local peak,advanced=0,0
    local function sample()
        if not active() then return end
        peak=math.max(peak,r.Track_GetPeakInfo(tr,0))
        advanced=math.max(advanced,r.GetPlayPosition()-pos)
        -- REAPER may stop the transport while finishing command-line startup.
        if not restarted and advanced==0 and r.time_precise()-start>1 and r.GetPlayState()==0 then
            restarted=true
            r.SetEditCurPos(pos,true,false)
            r.OnPlayButton()
            start=r.time_precise()
        end
        if advanced>=8.7+step*2 and step<4 then
            local _,mode=r.TrackFX_GetFormattedParamValue(automation,0,param(automation,0,'Mode'),'')
            log('mode',j,step,mode)
            step=step+1
        end
        if advanced<14.9 and r.time_precise()-start<18 then r.defer(sample) return end
        if step~=4 or peak==0 then log('ERROR','incomplete playback',j) end
        log('editor',j,r.TrackFX_GetFloatingWindow(automation,0)~=nil)
        r.TrackFX_Show(automation,0,2)
        local _,pdc=r.TrackFX_GetNamedConfigParm(tr,0,'pdc')
        log('playback',j,'seconds',advanced,'peak',peak,'pdc',pdc)
        r.OnStopButton()
        if j<3 then r.defer(play) return end
        r.SetMediaTrackInfo_Value(master,'D_VOL',old)
        log('rate',r.GetAudioDeviceInfo('SRATE'))
        log(pcall(finish))
        f:close()
    end
    r.defer(sample)
end
play()
