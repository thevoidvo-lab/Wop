-- =============================================================================
-- SCRIPT MASTER V5.0 (MINIFIED COMPRESSED) - VIOLENCE DISTRICT
-- TARGET: Itel P55 5G (480 DPI) | Executor: Delta Mobile | REPO: thevoidvo-lab/Wop/Esce.lua
-- =============================================================================
local p,r,rs,l,w,u,cg=game:GetService("Players"),game:GetService("ReplicatedStorage"),game:GetService("RunService"),game:GetService("Lighting"),game:GetService("Workspace"),game:GetService("UserInputService"),game:GetService("CoreGui")
local lp,cam=p.LocalPlayer,w.CurrentCamera
local f={P=true,B=true,S=true,G=false,T=true,F=true,Po=true,E=true}
local fovc=Drawing.new("Circle")fovc.Thickness=1.5;fovc.Color=Color3.fromRGB(148,0,211)fovc.Filled=false;fovc.Transparency=0.8
local ganc=nil

local function drag(fr,dh)
    local dg,di,ds,sp
    dh.InputBegan:Connect(function(i)
        if i.UserInputType==Enum.UserInputType.MouseButton1 or i.UserInputType==Enum.UserInputType.Touch then
            dg=true;ds=i.Position;sp=fr.Position;i.Changed:Connect(function()if i.UserInputState==Enum.UserInputState.End then dg=false end end)
        end
    end)
    dh.InputChanged:Connect(function(i)if i.UserInputType==Enum.UserInputType.MouseMovement or i.UserInputType==Enum.UserInputType.Touch then di=i end end)
    u.InputChanged:Connect(function(i)
        if i==di and dg then local d=i.Position-ds;fr.Position=UDim2.new(sp.X.Scale,sp.X.Offset+d.X,sp.Y.Scale,sp.Y.Offset+d.Y)end
    end)
end

local function light()
    if not f.F then return end
    l.Ambient,l.OutdoorAmbient,l.Brightness,l.FogStart,l.FogEnd,l.GlobalShadows=Color3.fromRGB(255,255,255),Color3.fromRGB(255,255,255),3,999999,999999,false
    for _,o in ipairs(l:GetDescendants())do if o:IsA("Atmosphere")then o.Density=0 end end
end

local function potato()
    if not f.Po then return end;l.GlobalShadows=false
    for _,o in ipairs(w:GetDescendants())do if o:IsA("Texture")or o:IsA("Decal")then o.Transparency=1 end end
end

local function getTarg()
    local c,m=nil,130;local sc=Vector2.new(cam.ViewportSize.X/2,cam.ViewportSize.Y/2)
    for _,pl in ipairs(p:GetPlayers())do
        if pl~=lp and pl.Character and pl.Character:FindFirstChild("HumanoidRootPart") then
            local pos,os=cam:WorldToViewportPoint(pl.Character.HumanoidRootPart.Position)
            if os then local d=(Vector2.new(pos.X,pos.Y)-sc).Magnitude;if d<m then c=pl.Character;m=d end end
        end
    end
    return c
end

local function traj(t)
    local mh,th,h=lp.Character and lp.Character:FindFirstChild("HumanoidRootPart"),t:FindFirstChild("HumanoidRootPart"),t:FindFirstChildOfClass("Humanoid")
    if not mh or not th or not h then return nil end
    local d=(th.Position-mh.Position).Magnitude;local fp=th.Position+(th.Velocity*d*0.0055)
    local off=(d>=30 and d<=60)and 8.5 or(d>60 and(12+(d*0.14))or 0)
    return Vector3.new(fp.X,fp.Y+off,fp.Z)
end

rs.RenderStepped:Connect(function()
    fovc.Radius=130;fovc.Position=Vector2.new(cam.ViewportSize.X/2,cam.ViewportSize.Y/2)fovc.Visible=f.S
end)

local old;old=hookmetamethod(game,"__namecall",function(self,...)
    local m,a=getnamecallmethod(),{...}
    if m=="FireServer" then
        if tostring(self)=="Spearthrow" and f.S then
            local t=getTarg()if t then local p=traj(t)if p then return old(self,unpack({p,115.0}))end end
        elseif tostring(self)=="SkillCheckResultEvent" and f.P then
            if a[1]=="success" or a[1]==nil then return old(self,unpack({"success",1}))end
        elseif tostring(self)=="KingScourgeHit" and f.B then return nil
        end
    end
    return old(self,...)
end)

rs.Heartbeat:Connect(function()
    if f.T and lp.Character and lp.Character:FindFirstChild("HumanoidRootPart")then
        local h,hu=lp.Character.HumanoidRootPart,lp.Character:FindFirstChildOfClass("Humanoid")
        if hu and hu.MoveDirection.Magnitude>0 then local v=hu.MoveDirection*hu.WalkSpeed;h.Velocity=Vector3.new(v.X,h.Velocity.Y,v.Z)end
    end
end)

local function toggleGate(st)
    local ex=cg:FindFirstChild("VD_G_M")if ex then ex:Destroy() end
    if ganc then ganc:Disconnect();ganc=nil end;if not st then return end
    local sg=Instance.new("ScreenGui",cg)sg.Name="VD_G_M"
    local btn=Instance.new("TextButton",sg)btn.Size,btn.Position,btn.BackgroundColor3,btn.Text=UDim2.new(0,90,0,90),UDim2.new(0.75,0,0.4,0),Color3.fromRGB(139,0,0),"TAP GATE"
    Instance.new("UICorner",btn).CornerRadius=UDim.new(1,0)drag(btn,btn)
    btn.MouseButton1Click:Connect(function()
        local c=lp.Character;local h=c and c:FindFirstChild("HumanoidRootPart")
        local gt=c and c:FindFirstChild("Gate")or(lp.Backpack and lp.Backpack:FindFirstChild("Gate"))
        if h and gt then
            local rm=r:GetService("Remotes").Items.Gate:FindFirstChild("gate")if rm then rm:FireServer(unpack({gt}))end
            if ganc then ganc:Disconnect() end;local lp=h.Position
            ganc=rs.Heartbeat:Connect(function()if c and h then h.CFrame=CFrame.new(lp)h.Velocity=Vector3.new(0,0,0)end end)
            task.delay(1.2,function()if ganc then ganc:Disconnect();ganc=nil end end)
        end
    end)
end

local function hl(i,c)
    if i:FindFirstChild("VDE")then return end
    local h=Instance.new("Highlight",i)h.Name="VDE"h.FillColor,h.OutlineColor,h.FillTransparency,h.OutlineTransparency,h.Adornee=c,Color3.fromRGB(255,255,255),0.5,0.2,i
end

rs.Heartbeat:Connect(function()
    if not f.E then for _,o in ipairs(w:GetDescendants())do if o.Name=="VDE" then o:Destroy() end end return end
    for _,pl in ipairs(p:GetPlayers())do
        if pl~=lp and pl.Character then
            local k=pl:GetAttribute("Killer")or pl:GetAttribute("Role")=="Killer"or pl.Character:FindFirstChild("Spearthrow")
            hl(pl.Character,k and Color3.fromRGB(255,0,0)or Color3.fromRGB(0,162,255))
        end
    end
    local m=w:FindFirstChild("Map")if m then
        for _,o in ipairs(m:GetDescendants())do
            if (o.Name:lower():find("hook")or o.Name:lower():find("pilar")or o.Name:lower():find("thorn"))and(o:IsA("Model")or o:IsA("BasePart"))then hl(o,Color3.fromRGB(0,255,0))end
        end
    end
end)

local mn=Instance.new("ScreenGui",cg)mn.Name="VD_M_V5"
local mf=Instance.new("Frame",mn)mf.Size,mf.Position,mf.BackgroundColor3,mf.BorderSizePixel=UDim2.new(0,210,0,330),UDim2.new(0.1,0,0.2,0),Color3.fromRGB(15,15,15),1
local ly=Instance.new("UIListLayout",mf)ly.Padding=UDim.new(0,4)
local pd=Instance.new("UIPadding",mf)pd.PaddingTop,pd.PaddingLeft,pd.PaddingRight=UDim.new(0,6),UDim2.new(0,6),UDim2.new(0,6)
local tl=Instance.new("TextButton",mf)tl.Size,tl.Text,tl.TextColor3,tl.Font,tl.TextSize,tl.BackgroundTransparency=UDim2.new(1,0,0,25),"MASTER v5.0 COMP",Color3.fromRGB(200,0,0),Enum.Font.SourceSansBold,15,1
local mb=Instance.new("TextButton",mn)mb.Size,mb.BackgroundColor3,mb.TextColor3,mb.Font,mb.TextSize,mb.Text,mb.Visible=UDim2.new(0,40,0,40),Color3.fromRGB(20,20,20),Color3.fromRGB(255,0,0),Enum.Font.SourceSansBold,16,"R",false
Instance.new("UICorner",mb).CornerRadius=UDim.new(1,0)drag(mf,tl)drag(mb,mb)

tl.MouseButton1Click:Connect(function()mf.Visible,mb.Visible,mb.Position=false,true,mf.Position end)
mb.MouseButton1Click:Connect(function()mb.Visible,mf.Visible,mf.Position=false,true,mb.Position end)

local function addT(n,k,cb)
    local b=Instance.new("TextButton",mf)b.Size,b.Font,b.TextSize,b.BorderSizePixel=UDim2.new(1,0,0,28),Enum.Font.SourceSans,13,0
    local function u()
        b.BackgroundColor3=f[k] and Color3.fromRGB(30,60,30)or Color3.fromRGB(40,40,40)
        b.Text=n..(f[k] and " : ON" or " : OFF")b.TextColor3=f[k] and Color3.fromRGB(255,255,255)or Color3.fromRGB(160,160,160)
    end
    b.MouseButton1Click:Connect(function()f[k]=not f[k];u()if cb then cb(f[k]) end end)u()
end

addT("Perfect SkillCheck","P")addT("Bypass KingScourge","B")addT("Veil Silent Aim","S")
addT("Gate Separate","G",function(v)toggleGate(v)end)addT("Turn Speed Fix","T")
addT("FullBright Map","F",function()light()end)addT("Potato Mode","Po",function()potato()end)addT("ESP Highlight","E")

light()potato()l.Changed:Connect(light)
lp.CharacterAdded:Connect(function()task.wait(1)potato()if f.G then toggleGate(true)end end)
