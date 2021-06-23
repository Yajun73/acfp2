function Reset()
{ 
  if (((TargetInterface.peekWord(0xE000EFB8) >> 4) & 3)==2) // Check DAUTHSTATUS
    {
      TargetInterface.error("Cannot reset device which has Secure invasive debug prohibited");
      return;
    }
  if (TargetInterface.implementation()=="j-link")
    {
      TargetInterface.resetAndStop(1000);
    }
  else
    {
      TargetInterface.pokeWord(0x50021104, 0x30); // RESET_MASK
      TargetInterface.pokeWord(0xE000EDFC, 0x1); // set VC_CORERESET in DEMCR
      TargetInterface.pokeWord(0xE000ED0C, 0x05FA0004); // set SYSRESETREQ in AIRCR
      TargetInterface.waitForDebugState(1000);
    }
}
